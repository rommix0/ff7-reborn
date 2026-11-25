/* MAGIC/BEATA.BIN: 0x801B0000-0x801B121C, then its TIM, two models, 16 guide points, two packet buffers and its motes
 * to 0x801DBC44. The screen fades, two models turn and grow at the targets' middle, and 120 motes rise from the ground
 * drawn as glowing streaks, each drifting towards its two nearest guide points; the targets are hit at frame 60.
 * Sound 0x8C. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* Single GTE moves and commands (battle_scene.c's). */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_cfc2(reg) ((int)gte_read_ctrl(reg))
#define gte_rtps() gte_cmd(0x180001)
#else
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
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#endif

/* The main task, at the targets' middle. */
typedef struct {
    short state;
    short frame;
    SVECTOR pos;
    short padC[2];
    short size;
} BeataMain;

/* A turning model. */
typedef struct {
    short state;
    short frame;
    SVECTOR pos;
    short turn, step;
    short scale;
} BeataModel;

/* The motes' task. */
typedef struct {
    short state;
    short frame;
    short pad4[7];
    short next; /* the next mote to set off */
} BeataMotes;

/* A mote (32 bytes, 120). */
typedef struct {
    int life; /* frames left to move, 0 not set off */
    SVECTOR pos;
    int padC[4];
    int slow; /* its steps are divided by this */
} BeataMote;

/* A guide point (16 bytes, 16): where, and the way it pulls. */
typedef struct {
    SVECTOR pos;
    SVECTOR pull;
} BeataGuide;

/* The motes' drawing, in the scratchpad. */
typedef struct {
    unsigned int *ot;
    int shift;
    unsigned char *packet;
    int padC[2];
    int otz;
    int flag;
    MATRIX camera;
    SVECTOR pos; /* the mote's next place */
    int pad44[6];
    int sxy, sxy_from;
    int best, second; /* the two nearest guide points' distances */
    int best_i, second_i;
} BeataWork;
#define WORK ((BeataWork *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_fade_in(int n);
void battle_fade_out(int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int abs(int x);

extern unsigned char beata_tim[]; /* the TIM */
extern unsigned char beata_model1[], beata_model2[]; /* the models */
extern BeataGuide beata_guides[16];
extern short beata_level; /* the fade's level */
extern unsigned char beata_packets1[0xC000], beata_packets2[0xC000]; /* the packets of the two frames */
extern void *beata_packet; /* the next free packet */
extern int *beata_flip; /* the flip task's record */
extern BeataMote beata_motes[120];
extern int beata_targets; /* the targets */
extern SVECTOR beata_middle; /* their middle */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72;
extern struct {
    short v;
} D_800F5B74;

void beata_init_motes(void);
void beata_begin(int targets);

/* Points the packets at the buffer of the frame being built; ends when it's the last task running. */
void beata_flip_task(void)
{
    beata_packet = !D_800F8368 ? beata_packets1 : beata_packets2;
    if (D_80162080 < 2)
        *beata_flip = -1;
}

void beata_start(int targets, int attacker)
{
    beata_begin(targets);
}

/* The first model: turns and grows for 50 frames, fading over the last 8. */
void beata_model1_task(void)
{
    BeataModel *t = (BeataModel *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    short s;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    s = t->scale;
    scale.vy = scale.vz = s;
    scale.vz = scale.vx = (short)(s / 3) + s;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = beata_model1;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 42)
        DRAW->shade -= (t->frame - 42) * 16;
    beata_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, beata_packet);
    if (t->frame >= 50)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->step;
    t->frame++;
}

/* The second model, the same. */
void beata_model2_task(void)
{
    BeataModel *t = (BeataModel *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    short s;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    s = t->scale;
    scale.vy = scale.vz = s;
    scale.vz = scale.vx = (short)(s / 3) + s;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = beata_model2;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 42)
        DRAW->shade -= (t->frame - 42) * 16;
    beata_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, beata_packet);
    if (t->frame >= 50)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->step;
    t->frame++;
}

void beata_draw_streak(BeataWork *w, SVECTOR *to, SVECTOR *from);

#ifdef NON_MATCHING
/* Hand-written: a mote's streak from where it was to where it goes, a flat quad at its head and a shaded triangle
 * back to its tail, both semi-transparent and linked at the head's depth. */
void beata_draw_streak(BeataWork *w, SVECTOR *to, SVECTOR *from)
{
    unsigned char *p;
    unsigned int *ot;

    gte_ldv0(to);
    gte_rtps();
    w->flag = gte_cfc2(31);
    if (w->flag & 0x60000)
        return;
    w->sxy = gte_mfc2(14);
    w->otz = gte_mfc2(19) >> 2;
    p = w->packet;
    gte_ldv0(from);
    gte_rtps();
    p[3] = 5; /* POLY_F4 */
    p[4] = 0x42;
    p[5] = 0x32;
    p[6] = 0x22;
    p[7] = 0x28 | 2;
    p[0x1B] = 6; /* POLY_G3 */
    p[0x1C] = 0x30;
    p[0x1D] = 0x14;
    p[0x1E] = 0x10;
    p[0x1F] = 0x30 | 2;
    p[0x24] = 0x32;
    p[0x25] = 0x16;
    p[0x26] = 0x12;
    p[0x2C] = p[0x2D] = p[0x2E] = 4;
    w->sxy_from = gte_mfc2(14);
    ((int *)p)[2] = w->sxy;
    ((int *)p)[3] = w->sxy + 0x10001;
    ((int *)p)[4] = w->sxy + 0xFFFF;
    ((int *)p)[5] = w->sxy + 0x20000;
    ((int *)p)[8] = w->sxy;
    ((int *)p)[10] = w->sxy + 0x20000;
    ((int *)p)[12] = w->sxy_from;
    ot = &w->ot[w->otz >> w->shift];
    *(unsigned int *)p = (*(unsigned int *)p & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
    *(unsigned int *)(p + 0x18) = (*(unsigned int *)(p + 0x18) & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((unsigned int)(p + 0x18) & 0xFFFFFF);
    w->packet = p + 0x34;
}
#else
INCLUDE_ASM("asm/magic/beata/nonmatchings/beata", beata_draw_streak);
#endif

/* Moves each mote that's set off by its two nearest guide points' pulls and draws its streak. */
void *beata_draw_motes(BeataWork *w)
{
    int i, j, x, y, z, dx, dy, dz;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 120; i++) {
        if (!beata_motes[i].life)
            continue;
        x = beata_motes[i].pos.vx;
        y = beata_motes[i].pos.vy;
        z = beata_motes[i].pos.vz;
        w->best = w->second = 0x7FFFFFFF;
        for (j = 0; j < 16; j++) {
            dx = x - beata_guides[j].pos.vx;
            dx = abs(dx);
            dy = y - beata_guides[j].pos.vy;
            dy = abs(dy);
            dz = z - beata_guides[j].pos.vz;
            dz = abs(dz);
            dx = dx + dy + dz;
            if (dx < w->best) {
                if (w->best < w->second) {
                    w->second = w->best;
                    w->second_i = w->best_i;
                }
                w->best = dx;
                w->best_i = j;
            }
        }
        j = beata_motes[i].slow;
        if (D_80062D98) {
            dx = dy = dz = 0;
        } else {
            dx = beata_guides[w->best_i].pull.vx / j + (beata_guides[w->second_i].pull.vx >> 1) / j;
            dy = beata_guides[w->best_i].pull.vy / j + (beata_guides[w->second_i].pull.vy >> 1) / j;
            dz = beata_guides[w->best_i].pull.vz / j + (beata_guides[w->second_i].pull.vz >> 1) / j;
            beata_motes[i].life--;
        }
        w->pos.vx = x + dx;
        w->pos.vy = y + dy;
        w->pos.vz = z + dz;
        beata_draw_streak(w, &w->pos, &beata_motes[i].pos);
        beata_motes[i].pos.vx = w->pos.vx;
        beata_motes[i].pos.vy = w->pos.vy;
        beata_motes[i].pos.vz = w->pos.vz;
    }
    return w->packet;
}

/* Scatters the motes on the ground around the targets' middle (none within 800 of it on x or z) and moves the guide
 * points there. */
void beata_init_motes(void)
{
    int xr = 8000, yr = 3000, zr = 8000;
    int i, j, x, y, z;

    for (i = 0; i < 120; i++) {
        beata_motes[i].life = 0;
        x = beata_middle.vx + rand() % xr - (xr >> 1);
        z = beata_middle.vz + rand() % zr - (zr >> 1);
        y = -(rand() % yr);
        if (x > 0) {
            if (x < 800)
                x += 800;
        } else if (x > -800) {
            x -= 800;
        }
        if (z > 0) {
            if (z < 800)
                z += 800;
        } else if (z > -800) {
            z -= 800;
        }
        beata_motes[i].pos.vx = x;
        beata_motes[i].pos.vy = y;
        beata_motes[i].pos.vz = z;
        for (j = 3; j >= 0; j--)
            beata_motes[i].padC[j] = 0;
        beata_motes[i].slow = (x & 0xF) + 0x56 + (z & 0xF) + ((y & 3) << 4);
    }
    for (i = 0; i < 16; i++) {
        beata_guides[i].pos.vx += beata_middle.vx;
        beata_guides[i].pos.vy += beata_middle.vy;
        beata_guides[i].pos.vz += beata_middle.vz;
    }
}

/* The motes: 10 more set off a frame for the first 12 frames; ends at 54. */
void beata_motes_task(void)
{
    BeataMotes *t;
    int i, n;

    WORK->shift = 2;
    WORK->ot = D_801517C0->ot;
    WORK->packet = beata_packet;
    WORK->camera = D_800FA63C.m;
    t = (BeataMotes *)&D_80162978[D_8015169C];
    beata_packet = beata_draw_motes(WORK);
    if (t->frame >= 54)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 12) {
        i = t->next;
        n = i + 10;
        for (; i < n; i++)
            beata_motes[i].life = rand() % 8 + 34;
        t->next = n;
    }
    t->frame++;
}

/* Fades the screen, starts the models and the motes at frame 14, eases D_800F5B74 up over 20 frames and back down
 * from 64, hits the targets at 60. */
void beata_main_task(void)
{
    BeataMain *t = (BeataMain *)&D_80162978[D_8015169C];
    BeataModel *m;
    int i, bit;

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_fade_in(10);
    if (t->frame == 14) {
        battle_fade_out(36);
        m = (BeataModel *)&D_80162978[battle_task_start(beata_model1_task)];
        m->pos = t->pos;
        m->turn = 0;
        m->step = -16;
        m->scale = (t->size << 12) / 2200;
        m = (BeataModel *)&D_80162978[battle_task_start(beata_model2_task)];
        m->pos = t->pos;
        m->pos.vy = -2500;
        m->turn = 0;
        m->step = -12;
        m->scale = (t->size << 12) / 2400;
        m = (BeataModel *)&D_80162978[battle_task_start(beata_motes_task)];
        ((BeataMotes *)m)->next = 0;
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    }
    if (t->frame >= 14 && t->frame < 34) {
        beata_level = (t->frame - 14) * 204;
        if (beata_level > 0x1000)
            beata_level = 0x1000;
    }
    if (t->frame >= 64) {
        beata_level = 0x1000 - (t->frame - 64) * 512;
        if (beata_level < 0)
            beata_level = 0;
    }
    if (t->frame == 60) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (beata_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 72) {
        beata_level = 0;
        t->state = -1;
    }
    D_800F5B74.v = beata_level;
    t->frame++;
}

void beata_setup_task(void)
{
    BeataMain *t;

    t = (BeataMain *)&D_80162978[D_8015169C];
    t->state = -1;
    t = (BeataMain *)&D_80162978[battle_task_start(beata_main_task)];
    battle_targets_middle(beata_targets, &t->pos);
    t->size = 0xF00;
    beata_middle = t->pos;
    beata_init_motes();
}

void beata_begin(int targets)
{
    beata_flip = (int *)&D_80162978[battle_task_start(beata_flip_task)];
    battle_queue_tim(beata_tim, 0, 0, 0);
    battle_task_start(beata_setup_task);
    beata_targets = targets;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x8C);
}
