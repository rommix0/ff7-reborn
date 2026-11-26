/* MAGIC/GESUI.BIN: 0x801B0000-0x801B0E9C, then its texture, flipbooks and draw records, then a sine table and its
 * packet buffers. A wave of water rolls across the ground from the attacker's side toward the targets: a grid of
 * 20 x 16 textured quads, heights from a sine table the entry fills, the wave front sweeping the grid as it shrinks,
 * fading in over 4 frames and out from 43. From frame 37 splashes burst on each target, hit at 40. Sound 0x132.
 * Two entries: the side the wave rolls in from is set by where the targets are, the comparison flipped. */

#include "magic.h"

/* libgte's inline macros as the game has them; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_ldv0(v) (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]))
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#else
#define gte_ldv0(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)"  \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR mid;    /* the targets' middle */
    short pad14[3];
    short kind;     /* which splash: its flipbook and scale */
} GesuiTask;
#define TASK(i) ((GesuiTask *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
int rand(void);
int rsin(int a);
unsigned short GetTPage(int tp, int abr, int x, int y);
unsigned short GetClut(int x, int y);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */

extern unsigned char gesui_texture[]; /* the texture */
extern short gesui_direction; /* the wave's direction along z: 1 or -1 */
extern BattleSpriteSet gesui_splash; /* the splash */
extern int *gesui_splash_flipbooks[2]; /* its flipbooks; [1] of each is its frame count */
extern short gesui_grey; /* the wave's grey */
extern short gesui_front_speed; /* the wave front's speed */
extern unsigned char gesui_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *gesui_packet; /* the next free packet */
extern short gesui_sine[4096]; /* rsin of each angle, filled by the entry */
extern short gesui_targets; /* the targets */

void gesui_begin(int targets, int attacker);
void gesui_begin2(int targets, int attacker);

void gesui_start(int targets, int attacker)
{
    gesui_begin(targets, attacker);
}

void gesui_start2(int targets, int attacker)
{
    gesui_begin2(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void gesui_flip_task(void)
{
    GesuiTask *t = TASK(D_8015169C);

    gesui_packet = (POLY_FT4 *)gesui_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash on a target; its flipbook once through. */
void gesui_splash_task(void)
{
    GesuiTask *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, !t->kind ? 0x1800 : 0x2800, 0);
    gesui_splash.frame = t->frame;
    gesui_splash.data = (unsigned char *)gesui_splash_flipbooks[t->kind];
    gesui_packet = battle_draw_sprite_set(&gesui_splash, D_801517C0->ot, 12, gesui_packet);
    if (D_80062D98)
        return;
    if (++t->frame == gesui_splash_flipbooks[t->kind][1])
        t->state = -1;
}

/* Mirrors a texture coordinate pair across the page's edge: the texture tiles back and forth over the grid. */
void gesui_mirror_uv(unsigned char *a, unsigned char *b)
{
    if (!*a)
        *a = 0xFF;
    else
        *a = -*a;
    if (*b == 0xFF)
        *b = 0;
    else
        *b = -*b;
}

/* The wave's height at phase (0 to 0x800, a half sine; outside it flat) and column. */
short gesui_wave_height(short phase, short column);

#ifdef NON_MATCHING
/* Register allocation: the game extends column into v1 after the 625 multiply, this C into a0 before it (so the
 * load delay after the first lh is filled and the function is one instruction short); 15 forms tried. */
short gesui_wave_height(short phase, short column)
{
    int h;

    if (phase < 0 || phase > 0x800)
        phase = 0;
    h = -gesui_sine[phase] * 40000 >> 16;
    return gesui_sine[column * 96 + 256] * h * 16 >> 16;
}
#else
INCLUDE_ASM("asm/magic/gesui/nonmatchings/gesui", gesui_wave_height);
#endif

/* The wave: rows of quads rolling along z, the front at frame x speed, 50 frames. */
void gesui_wave_task(void)
{
    GesuiTask *t = TASK(D_8015169C);
    SVECTOR v[4];
    int otz;
    POLY_FT4 *p;
    unsigned short clut, tpage;
    short front, i, j, row, grey;
    int x, z;

    front = t->frame * gesui_front_speed - 1000;
    tpage = GetTPage(0, 1, 0x300, 0);
    clut = GetClut(0x80, 0x1E0);
    p = gesui_packet;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = -4; i < 16; i++) {
        for (j = 0; j < 16; j++) {
            row = i - front / 1000;
            z = front + (row - 8) * 1000;
            x = (j - 8) * 1000;
            v[0].vx = x;
            v[1].vx = x + 1000;
            v[2].vx = x;
            v[3].vx = x + 1000;
            v[1].vz = v[0].vz = z * gesui_direction;
            v[3].vz = v[2].vz = (z + 1000) * gesui_direction;
            v[0].vy = gesui_wave_height(t->frame * 160 - row * 400, j) - 200;
            v[2].vy = gesui_wave_height(t->frame * 160 - (row + 1) * 400, j) - 200;
            v[1].vy = gesui_wave_height(t->frame * 160 - row * 400, j + 1) - 200;
            v[3].vy = gesui_wave_height(t->frame * 160 - (row + 1) * 400, j + 1) - 200;
            gte_ldv3(&v[0], &v[1], &v[2]);
            gte_rtpt();
            gte_stsxy3(&p->x0, &p->x1, &p->x2);
            gte_ldv0(&v[3]);
            gte_rtps();
            gte_stsxy(&p->x3);
            gte_avsz4();
            gte_stotz(&otz);
            if (otz <= 0)
                continue;
            p->tag = 0x09000000;
            grey = gesui_grey;
            *(unsigned int *)&p->r0 = grey * 0x10101 + (grey == 0x80 ? 0x2C000000 : 0x2E000000);
            p->u0 = j << 6;
            p->v0 = row << 6;
            p->u1 = (j + 1) << 6;
            p->v1 = row << 6;
            p->u2 = j << 6;
            p->v2 = (row + 1) << 6;
            p->u3 = (j + 1) << 6;
            p->v3 = (row + 1) << 6;
            if (!p->u1)
                p->u1 = p->u3 = 0xFF;
            if (!p->v2)
                p->v2 = p->v3 = 0xFF;
            if ((j & 7) >= 4) {
                gesui_mirror_uv(&p->u0, &p->u1);
                gesui_mirror_uv(&p->u2, &p->u3);
            }
            if ((row & 7) >= 4) {
                gesui_mirror_uv(&p->v0, &p->v2);
                gesui_mirror_uv(&p->v1, &p->v3);
            }
            p->tpage = tpage;
            p->clut = clut;
            addPrim(&D_801517C0->ot[otz >> 2], p);
            p++;
        }
    }
    gesui_packet = p;
    if (D_80062D98)
        return;
    gesui_front_speed -= 3;
    if (t->frame < 4)
        gesui_grey += 0x20;
    if (t->frame >= 0x2B)
        gesui_grey -= 0x10;
    if (++t->frame == 0x32)
        t->state = -1;
}

/* The effect's run, 60 frames. */
void gesui_main_task(void)
{
    GesuiTask *t = TASK(D_8015169C);
    GesuiTask *n;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        battle_ease_start(0x1000, 4);
    }
    if (t->frame == 20)
        battle_ease_start(0, 8);
    if (!t->frame)
        battle_task_start(gesui_wave_task);
    if (t->frame >= 0x25 && t->frame < 0x2C) {
        for (i = 0; i < 10; i++) {
            if (gesui_targets >> i & 1) {
                n = TASK(battle_task_start(gesui_splash_task));
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 600 - 300;
                n->pos.vy += rand() % 600 - 300;
                n->pos.vz += rand() % 600 - 300;

                n->kind = 1;
                n = TASK(battle_task_start(gesui_splash_task));
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 1400 - 700;
                n->pos.vy += rand() % 1400 - 700;
                n->pos.vz += rand() % 1400 - 700;

                n->kind = 0;
            }
        }
    }
    if (t->frame == 0x28) {
        for (i = 0; i < 10; i++) {
            if (gesui_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 0x3C)
        t->state = -1;
}

/* The entry for one side: the wave rolls toward -z if the targets are behind the attacker. */
void gesui_begin(int targets, int attacker)
{
    GesuiTask *t;
    short i;

    battle_queue_tim(gesui_texture, 0, 0, 0);
    gesui_targets = targets;
    for (i = 0; i < 0x1000; i++)
        gesui_sine[i] = rsin(i);
    t = TASK(battle_task_start(gesui_main_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->mid);
    if (t->pos.vz > t->mid.vz)
        gesui_direction *= -1;
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x132, attacker, 0x40);
    battle_task_start(gesui_flip_task);
}

/* The entry for the other side: the same, the comparison the other way round. */
void gesui_begin2(int targets, int attacker)
{
    GesuiTask *t;
    short i;

    battle_task_start(gesui_flip_task);
    battle_queue_tim(gesui_texture, 0, 0, 0);
    gesui_targets = targets;
    for (i = 0; i < 0x1000; i++)
        gesui_sine[i] = rsin(i);
    t = TASK(battle_task_start(gesui_main_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->mid);
    if (t->pos.vz < t->mid.vz)
        gesui_direction *= -1;
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x132, attacker, 0x40);
}
