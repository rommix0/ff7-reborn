/* MAGIC/WEP4.BIN: 0x801B0000-0x801B3A98, then its texture, models and sprites, the dust pools and the targets' saved
 * places. Dust streams off the attacker from its first frame (three pools: up its front, from bones 8 and 10, from
 * bones 21 and 23); at 92 three walls of glowing slabs rise in front of it, at 126 stones burst from the ground by
 * the targets, at 128-132 rocks fly up and the targets are thrown into the air spinning, hit as they land. The screen
 * fades in at 124 and out at 125. Sounds 0x18C at 1, 0x130 at 92 (at the attacker), 0x176 at 126 (at the targets).
 * GCC 2.7.2, ASPSX 2.21 with --expand-div, -G0. */

#include "magic.h"

/* libgte's inline macros as the game has them; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_stszotz(p) (*(int *)(p) = (int)gte_read(19) >> 2)
#else
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_stszotz(p)                                                                                                 \
    __asm__ volatile("mfc2 $12, $19\nnop\nsra $12, $12, 2\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#endif

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_fade_in(int n);
void battle_fade_out(int n);
int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

extern unsigned char D_800FAFDC; /* set while the effect runs */

/* A target thrown up: spun about x and z, its height y rising by vy (vy falling by accel); top its highest bone's
 * height. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* its bone 0 */
    short top;
    short padE[2];
    short y;
    short spin_x, spin_z;
    short vy, accel;
    short actor;
} WepLift;

/* A rock flying up, spinning, falling back; model kind, gone at life, fading from fade. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, vy, rz, gravity;
    short scale, rx_speed, kind, rz_speed;
    short life, fade;
} WepRock;

/* A stone pushing up from the ground by the targets, after delay frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short turn, spin;
    short pad10[2];
    short scale;
    short pad16;
    short height, rise;
    short delay;
} WepStone;

/* A glowing slab of a wall: width shrinks by shrink from frame hold, the slab drifts aside by drift. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short width, drift, hold, shrink;
} WepSlab;

/* A spark (nothing starts one). */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short scale;
} WepSpark;

/* A dust pool's task, and the main task (group the next pool). */
typedef struct {
    short state, frame;
    short pad4[12];
    short group;
} WepGroup;

typedef union {
    WepGroup group;
    WepSlab slab;
    WepStone stone;
    WepRock rock;
    WepLift lift;
} WepTask;

/* A mote of dust in a pool: alive while live is set. */
typedef struct {
    short live, frame;
    SVECTOR pos;
    short vx, vy, vz;
    short pad12[2];
    short scale;
} WepMote;

extern unsigned char wep4_texture[]; /* the texture */
extern unsigned char wep4_stone_model[]; /* a stone */
extern unsigned char *wep4_rock_models[3]; /* the rocks */
extern BattleSpriteSet wep4_dust, wep4_dust2, wep4_dust_rise, wep4_spark; /* dust, dust, dust, a spark */
extern int wep4_rock_sizes[3], wep4_rock_scales[3]; /* each rock's size over its scale */
extern unsigned char wep4_packets0[0xC000], wep4_packets1[0xC000]; /* the packets of the two frames */
extern void *wep4_packet; /* the next free packet */
extern int *wep4_flip; /* the packet task's record: -1 into its first word ends it */
extern int wep4_targets; /* the targets */
extern int wep4_attacker; /* the attacker */
extern SVECTOR wep4_targets_middle; /* the targets' middle */
extern SVECTOR wep4_attacker_pos; /* the attacker's bone 0 */
extern WepMote wep4_dust_pools[3][100]; /* the dust pools */
extern int wep4_target_list[10]; /* the targets, one by one */
extern int wep4_target_count; /* how many */
extern SVECTOR wep4_saved_pos[10], wep4_saved_rot[10]; /* each target's place and turn before it was thrown */
extern unsigned char wep4_saved_flags[10]; /* and its flags25 */

void wep4_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void wep4_flip_task(void)
{
    wep4_packet = !D_800F8368 ? wep4_packets0 : wep4_packets1;
    if (D_80162080 < 2)
        *wep4_flip = -1;
}

void wep4_start(int targets, int attacker)
{
    wep4_begin(targets, attacker);
}

/* The highest and lowest of an actor's bones. */
void wep4_bone_span(short actor, short *top, short *bottom)
{
    SVECTOR p;
    int i, lo = 0x7FFF, hi = -0x8000;

    for (i = 0; i < D_801518E4[actor].bone_count; i++) {
        battle_bone_position(actor, i, &p);
        if (p.vy < lo)
            lo = p.vy;
        if (p.vy > hi)
            hi = p.vy;
    }
    *top = lo;
    *bottom = hi;
}

/* Throws a target up spinning; it lands at its own place, is hit and put back as it was at frame 30. */
void wep4_lift_task(void)
{
    SVECTOR d, r, p;
    MATRIX m;
    WepLift *t;
    int actor;

    if (D_80062D98)
        return;
    t = (WepLift *)&D_80162978[D_8015169C];
    actor = t->actor;
    if (!t->frame) {
        wep4_saved_pos[actor] = D_801518E4[actor].node.pos;
        wep4_saved_rot[actor] = D_801518E4[actor].node.rot;
        wep4_saved_flags[actor] = D_801518E4[actor].flags25;
        D_801518E4[actor].flags25 |= 0x11;
        wep4_bone_span(actor, &t->top, &d.vx);
        battle_bone_position(actor, D_801518E4[actor].bone[0], &t->pos);
        t->spin_x = rand() % 180 + 168;
        t->spin_z = rand() % 208 + 150;
        t->vy = -(rand() % 200 + 550);
        t->accel = rand() % 14 + 34;
        t->y = wep4_saved_pos[actor].vy;
        t->frame++;
        return;
    }
    t->y += t->vy;
    t->vy += t->accel;
    t->accel += t->accel >> 4;
    D_801518E4[actor].node.rot.vx += t->spin_x;
    D_801518E4[actor].node.rot.vz += t->spin_z;
    RotMatrixYXZ(&D_801518E4[actor].node.rot, &m);
    d.vx = t->pos.vx - wep4_saved_pos[actor].vx;
    d.vy = t->pos.vy - wep4_saved_pos[actor].vy;
    d.vz = t->pos.vz - wep4_saved_pos[actor].vz;
    ApplyMatrixSV(&m, &d, &r);
    p.vx = wep4_saved_pos[actor].vx + d.vx - r.vx;
    p.vy = wep4_saved_pos[actor].vy + d.vy - r.vy + t->y - t->pos.vy;
    p.vz = wep4_saved_pos[actor].vz + d.vz - r.vz;
    if (t->y < wep4_saved_pos[actor].vy) {
        if (t->spin_x)
            D_801518E4[actor].node.pos = p;
    } else if (t->spin_x && t->spin_z) {
        D_801518E4[actor].node.pos = wep4_saved_pos[actor];
        D_801518E4[actor].node.pos.vy = t->pos.vy;
        D_801518E4[actor].node.rot.vx = 0x800;
        D_801518E4[actor].node.rot.vy = ((unsigned short)t->spin_x + (unsigned short)t->spin_z) * 4;
        D_801518E4[actor].node.rot.vz = 0;
        t->spin_x = t->spin_z = 0;
        battle_queue_target_hit(actor);
    }
    if (t->frame >= 30) {
        D_801518E4[actor].node.pos = wep4_saved_pos[actor];
        D_801518E4[actor].node.rot = wep4_saved_rot[actor];
        if (!(wep4_saved_flags[actor] & 0x10))
            D_801518E4[actor].flags25 &= ~0x10;
        if (!(wep4_saved_flags[actor] & 1))
            D_801518E4[actor].flags25 &= ~1;
        t->state = -1;
    }
    t->frame++;
}

void wep4_rock_task(void)
{
    SVECTOR rot;
    MATRIX m, unused; /* unused takes 32 bytes of the game's frame */
    VECTOR scale;
    WepRock *t = (WepRock *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000; /* the scratchpad */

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
    d->model = wep4_rock_models[t->kind];
    d->flags = 0;
    d->uv = 0;
    d->shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= t->fade) {
        d->flags = 8;
        d->shade = 0x80 - (t->frame - t->fade) * 21;
    }
    wep4_packet = battle_draw_part(d, D_801517C0->ot, 12, wep4_packet);
    if (t->frame >= t->life)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->vy;
    t->vy += t->gravity;
    if (t->vy >= -49)
        t->vy = -50;
    else
        t->gravity += t->gravity >> 4;
    t->rx += t->rx_speed;
    t->rz += t->rz_speed;
    t->frame++;
}

void wep4_stone_task(void)
{
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    WepStone *t = (WepStone *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000;

    if (t->delay > 0) {
        if (!D_80062D98)
            t->delay--;
        return;
    }
    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->scale;
    scale.vy = t->height;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = wep4_stone_model;
    d->flags = 8;
    d->uv = 0;
    d->shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= 12)
        d->shade = 0x80 - (t->frame - 12) * 16;
    wep4_packet = battle_draw_part(d, D_801517C0->ot, 12, wep4_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->spin;
    t->height += t->rise;
    t->rise -= t->rise / 2;
    if (t->height < 0)
        t->height = 0;
    t->frame++;
}

/* A slab: two gouraud quads, the lower from the ground up to pos in colour, the upper from there 500 higher fading to
 * black. */
void wep4_slab_task(void)
{
    SVECTOR v0, v1, v2, v3, v4, v5;
    int otz, z;
    POLY_G4 *p, *next;
    WepSlab *t = (WepSlab *)&D_80162978[D_8015169C];

    v0.vx = v2.vx = v4.vx = t->pos.vx - (t->width >> 1);
    v1.vx = v3.vx = v5.vx = t->pos.vx + (t->width >> 1);
    v0.vy = v1.vy = t->pos.vy;
    v2.vy = v3.vy = 0;
    v4.vy = v5.vy = t->pos.vy - 500;
    v0.vz = v1.vz = v2.vz = v3.vz = v4.vz = v5.vz = t->pos.vz;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = (POLY_G4 *)wep4_packet;
    next = p + 1;
    gte_ldv3(&v0, &v1, &v2);
    gte_rtpt();
    gte_stsxy3(&p[0].x0, &p[0].x1, &p[0].x2);
    gte_stszotz(&otz);
    z = otz >> 2;
    if (z > 0) {
        gte_ldv3(&v3, &v4, &v5);
        gte_rtpt();
        gte_stsxy3(&p[0].x3, &p[1].x0, &p[1].x1);
        *(int *)&p[1].r3 = *(int *)&p[1].r2 = *(int *)&p[0].r1 = *(int *)&p[0].r0 = 0x70A060;
        *(int *)&p[0].r3 = *(int *)&p[0].r2 = 0x305020;
        *(int *)&p[1].r1 = *(int *)&p[1].r0 = 0;
        *(int *)&p[1].x2 = *(int *)&p[0].x0;
        *(int *)&p[1].x3 = *(int *)&p[0].x1;
        setlen(&p[0], 8);
        setcode(&p[0], 0x3A);
        addPrim(&D_801517C0->ot[z], &p[0]);
        setlen(&p[1], 8);
        setcode(&p[1], 0x3A);
        addPrim(&D_801517C0->ot[z], next);
        next = p + 2;
    }
    wep4_packet = next;
    if (t->frame >= 26)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= t->hold) {
        t->width -= t->shrink;
        t->shrink += t->shrink >> 5;
        if (t->width < 2)
            t->width = 2;
        t->pos.vx += t->drift;
        t->drift += t->drift >> 5;
    }
    t->frame++;
}

void wep4_slab2_task(void)
{
    SVECTOR v0, v1, v2, v3, v4, v5;
    int otz, z;
    POLY_G4 *p, *next;
    WepSlab *t = (WepSlab *)&D_80162978[D_8015169C];

    v0.vx = v2.vx = v4.vx = t->pos.vx - (t->width >> 1);
    v1.vx = v3.vx = v5.vx = t->pos.vx + (t->width >> 1);
    v0.vy = v1.vy = t->pos.vy;
    v2.vy = v3.vy = 0;
    v4.vy = v5.vy = t->pos.vy - 500;
    v0.vz = v1.vz = v2.vz = v3.vz = v4.vz = v5.vz = t->pos.vz;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = (POLY_G4 *)wep4_packet;
    next = p + 1;
    gte_ldv3(&v0, &v1, &v2);
    gte_rtpt();
    gte_stsxy3(&p[0].x0, &p[0].x1, &p[0].x2);
    gte_stszotz(&otz);
    z = otz >> 2;
    if (z > 0) {
        gte_ldv3(&v3, &v4, &v5);
        gte_rtpt();
        gte_stsxy3(&p[0].x3, &p[1].x0, &p[1].x1);
        *(int *)&p[1].r3 = *(int *)&p[1].r2 = *(int *)&p[0].r1 = *(int *)&p[0].r0 = 0xB07070;
        *(int *)&p[0].r3 = *(int *)&p[0].r2 = 0x603030;
        *(int *)&p[1].r1 = *(int *)&p[1].r0 = 0;
        *(int *)&p[1].x2 = *(int *)&p[0].x0;
        *(int *)&p[1].x3 = *(int *)&p[0].x1;
        setlen(&p[0], 8);
        setcode(&p[0], 0x3A);
        addPrim(&D_801517C0->ot[z], &p[0]);
        setlen(&p[1], 8);
        setcode(&p[1], 0x3A);
        addPrim(&D_801517C0->ot[z], next);
        next = p + 2;
    }
    wep4_packet = next;
    if (t->frame >= 26)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= t->hold) {
        t->width -= t->shrink;
        t->shrink += t->shrink >> 5;
        if (t->width < 2)
            t->width = 2;
    }
    t->frame++;
}

void wep4_slab3_task(void)
{
    SVECTOR v0, v1, v2, v3, v4, v5;
    int otz, z;
    POLY_G4 *p, *next;
    WepSlab *t = (WepSlab *)&D_80162978[D_8015169C];

    v0.vx = v2.vx = v4.vx = t->pos.vx - (t->width >> 1);
    v1.vx = v3.vx = v5.vx = t->pos.vx + (t->width >> 1);
    v0.vy = v1.vy = t->pos.vy;
    v2.vy = v3.vy = 0;
    v4.vy = v5.vy = t->pos.vy - 400;
    v0.vz = v1.vz = v2.vz = v3.vz = v4.vz = v5.vz = t->pos.vz;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = (POLY_G4 *)wep4_packet;
    next = p + 1;
    gte_ldv3(&v0, &v1, &v2);
    gte_rtpt();
    gte_stsxy3(&p[0].x0, &p[0].x1, &p[0].x2);
    gte_stszotz(&otz);
    z = otz >> 2;
    if (z > 0) {
        gte_ldv3(&v3, &v4, &v5);
        gte_rtpt();
        gte_stsxy3(&p[0].x3, &p[1].x0, &p[1].x1);
        *(int *)&p[1].r3 = *(int *)&p[1].r2 = *(int *)&p[0].r1 = *(int *)&p[0].r0 = 0xB0B0B0;
        *(int *)&p[0].r3 = *(int *)&p[0].r2 = 0x707070;
        *(int *)&p[1].r1 = *(int *)&p[1].r0 = 0;
        *(int *)&p[1].x2 = *(int *)&p[0].x0;
        *(int *)&p[1].x3 = *(int *)&p[0].x1;
        setlen(&p[0], 8);
        setcode(&p[0], 0x3A);
        addPrim(&D_801517C0->ot[z], &p[0]);
        setlen(&p[1], 8);
        setcode(&p[1], 0x3A);
        addPrim(&D_801517C0->ot[z], next);
        next = p + 2;
    }
    wep4_packet = next;
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= t->hold) {
        t->width -= t->shrink;
        t->shrink += t->shrink >> 4;
        if (t->width < 2)
            t->width = 2;
    }
    t->frame++;
}

/* Dust from the attacker's bones 8 and 10, more of it as the frames go, frames 32-111. */
void wep4_dust_task(void)
{
    SVECTOR a, b, rot;
    MATRIX m;
    VECTOR scale;
    WepGroup *t = (WepGroup *)&D_80162978[D_8015169C];
    WepMote *pool = wep4_dust_pools[t->group];
    int i, k, n, size, m_i, z;

    battle_bone_position(wep4_attacker, 8, &a);
    battle_bone_position(wep4_attacker, 10, &b);
    rot.vx = 0;
    rot.vy = 0x800;
    rot.vz = 0;
    for (m_i = 0; m_i < 100; m_i++) {
        if (!pool[m_i].live)
            continue;
        wep4_dust.frame = pool[m_i].frame;
        z = pool[m_i].vz;
        pool[m_i].pos.vz = z & 1 ? wep4_attacker_pos.vz + z : wep4_attacker_pos.vz - z;
        RotMatrix(&rot, &m);
        scale.vx = scale.vy = scale.vz = pool[m_i].scale;
        ScaleMatrix(&m, &scale);
        battle_place_under_camera(&pool[m_i].pos, -(pool[m_i].scale >> 3), &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        wep4_packet = battle_draw_sprite_set(&wep4_dust, D_801517C0->ot, 12, wep4_packet);
        if (D_80062D98)
            continue;
        pool[m_i].pos.vx += pool[m_i].vx;
        pool[m_i].pos.vy += pool[m_i].vy;
        pool[m_i].vx -= pool[m_i].vx >> 3;
        pool[m_i].vy -= pool[m_i].vy >> 3;
        if (pool[m_i].frame >= 7)
            pool[m_i].live = 0;
        pool[m_i].frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 118)
        t->state = -1;
    if (t->frame >= 32 && t->frame < 112) {
        n = t->frame >> 4;
        size = 0x1900;
        if (!n)
            n = 1;
        if (n >= 2)
            n = 2;
        for (i = 0; i < n; i++) {
            for (k = 0; k < 100; k++)
                if (!pool[k].live)
                    break;
            if (k >= 100)
                break;
            pool[k].live = 1;
            pool[k].frame = 0;
            pool[k].pos.vx = a.vx + (700 - rand() % 1100);
            pool[k].pos.vy = a.vy - (900 - rand() % 1400);
            pool[k].pos.vz = rand() % 1000 + 700;
            pool[k].vx = -(rand() % 55 + 30);
            pool[k].vy = rand() % 40 + 28;
            pool[k].scale = size * (rand() % 2816 + 0xB00) >> 12;
        }
        for (i = 0; i < n; i++) {
            for (k = 0; k < 100; k++)
                if (!pool[k].live)
                    break;
            if (k >= 100)
                break;
            pool[k].live = 1;
            pool[k].frame = 0;
            pool[k].pos.vx = b.vx - rand() % 2100 + 2000;
            pool[k].pos.vy = b.vy - (600 - rand() % 1200);
            pool[k].pos.vz = rand() % 900 + 700;
            pool[k].vx = -(rand() % 105 + 60);
            pool[k].vy = rand() % 40 + 28;
            pool[k].scale = size * (rand() % 2048 + 0xA00) >> 12;
        }
    }
    t->frame++;
}

/* Dust from the attacker's bones 21 and 23, flying the other way. */
void wep4_dust2_task(void)
{
    SVECTOR a, b;
    WepGroup *t = (WepGroup *)&D_80162978[D_8015169C];
    WepMote *pool = wep4_dust_pools[t->group];
    int i, k, n, size, m_i, z;

    battle_bone_position(wep4_attacker, 21, &a);
    battle_bone_position(wep4_attacker, 23, &b);
    for (m_i = 0; m_i < 100; m_i++) {
        if (!pool[m_i].live)
            continue;
        wep4_dust2.frame = pool[m_i].frame;
        z = pool[m_i].vz;
        pool[m_i].pos.vz = z & 1 ? wep4_attacker_pos.vz + z : wep4_attacker_pos.vz - z;
        battle_place_scaled(&pool[m_i].pos, pool[m_i].scale, -(pool[m_i].scale >> 3));
        wep4_packet = battle_draw_sprite_set(&wep4_dust2, D_801517C0->ot, 12, wep4_packet);
        if (D_80062D98)
            continue;
        pool[m_i].pos.vx += pool[m_i].vx;
        pool[m_i].pos.vy += pool[m_i].vy;
        pool[m_i].vx -= pool[m_i].vx >> 3;
        pool[m_i].vy -= pool[m_i].vy >> 3;
        if (pool[m_i].frame >= 7)
            pool[m_i].live = 0;
        pool[m_i].frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 118)
        t->state = -1;
    if (t->frame >= 32 && t->frame < 112) {
        n = t->frame >> 4;
        size = 0x1900;
        if (!n)
            n = 1;
        if (n >= 2)
            n = 2;
        for (i = 0; i < n; i++) {
            for (k = 0; k < 100; k++)
                if (!pool[k].live)
                    break;
            if (k >= 100)
                break;
            pool[k].live = 1;
            pool[k].frame = 0;
            pool[k].pos.vx = a.vx - (700 - rand() % 1100);
            pool[k].pos.vy = a.vy - (900 - rand() % 1400);
            pool[k].pos.vz = rand() % 1000 + 700;
            pool[k].vx = rand() % 55 + 30;
            pool[k].vy = rand() % 40 + 28;
            pool[k].scale = size * (rand() % 2816 + 0xB00) >> 12;
        }
        for (i = 0; i < n; i++) {
            for (k = 0; k < 100; k++)
                if (!pool[k].live)
                    break;
            if (k >= 100)
                break;
            pool[k].live = 1;
            pool[k].frame = 0;
            pool[k].pos.vx = b.vx + rand() % 2100 - 2000;
            pool[k].pos.vy = b.vy - (600 - rand() % 1200);
            pool[k].pos.vz = rand() % 900 + 700;
            pool[k].vx = rand() % 105 + 60;
            pool[k].vy = rand() % 40 + 28;
            pool[k].scale = size * (rand() % 2048 + 0xA00) >> 12;
        }
    }
    t->frame++;
}

/* Dust rising up the attacker's front, both sides, frames 1-76. */
void wep4_dust_rise_task(void)
{
    WepGroup *t = (WepGroup *)&D_80162978[D_8015169C];
    WepMote *pool = wep4_dust_pools[t->group];
    int i, k, n, size;

    for (i = 0; i < 100; i++) {
        if (!pool[i].live)
            continue;
        wep4_dust_rise.frame = pool[i].frame;
        battle_place_scaled(&pool[i].pos, pool[i].scale, -(pool[i].scale >> 3));
        wep4_packet = battle_draw_sprite_set(&wep4_dust_rise, D_801517C0->ot, 12, wep4_packet);
        if (D_80062D98)
            continue;
        pool[i].pos.vx += pool[i].vx;
        pool[i].pos.vy += pool[i].vy;
        pool[i].pos.vz += pool[i].vz;
        pool[i].vx -= pool[i].vx >> 4;
        pool[i].vy -= pool[i].vy >> 4;
        pool[i].vz -= pool[i].vz >> 4;
        if (pool[i].frame >= 15)
            pool[i].live = 0;
        pool[i].frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 91)
        t->state = -1;
    if (t->frame >= 1 && t->frame < 77) {
        n = t->frame >> 3;
        size = 0x1900;
        if (!n)
            n = 1;
        if (n >= 3)
            n = 3;
        for (i = 0; i < n; i++) {
            for (k = 0; k < 100; k++)
                if (!pool[k].live)
                    break;
            if (k >= 100)
                break;
            pool[k].live = 1;
            pool[k].frame = 0;
            pool[k].pos.vx = rand() % 2600 + 400;
            pool[k].pos.vy = wep4_attacker_pos.vy - 400;
            pool[k].pos.vz = wep4_attacker_pos.vz - (150 - rand() % 300);
            pool[k].vx = rand() % 55 + 30;
            pool[k].vy = rand() % 80 + 160;
            pool[k].vz = -(rand() % 60 + 20);
            pool[k].scale = size * (rand() % 2048 + 0xB00) >> 12;
        }
        for (i = 0; i < n; i++) {
            for (k = 0; k < 100; k++)
                if (!pool[k].live)
                    break;
            if (k >= 100)
                break;
            pool[k].live = 1;
            pool[k].frame = 0;
            pool[k].pos.vx = -(rand() % 2600 + 400);
            pool[k].pos.vy = wep4_attacker_pos.vy - 400;
            pool[k].pos.vz = wep4_attacker_pos.vz + (150 - rand() % 300);
            pool[k].vx = -(rand() % 55 + 30);
            pool[k].vy = rand() % 80 + 160;
            pool[k].vz = rand() % 60 + 20;
            pool[k].scale = size * (rand() % 2048 + 0xB00) >> 12;
        }
    }
    t->frame++;
}

void wep4_spark_task(void)
{
    WepSpark *t = (WepSpark *)&D_80162978[D_8015169C];

    wep4_spark.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    wep4_packet = battle_draw_sprite_set(&wep4_spark, D_801517C0->ot, 12, wep4_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx -= t->vel.vx >> 4;
    t->vel.vy -= t->vel.vy >> 4;
    t->vel.vz -= t->vel.vz >> 4;
    t->frame++;
}

void wep4_main_task(void)
{
    SVECTOR p;
    WepGroup *t;
    WepTask *n, *r;
    int i, count, w, total, a;

    battle_bone_position(wep4_attacker, D_801518E4[wep4_attacker].bone[0], &wep4_attacker_pos);
    if (D_80062D98)
        return;
    t = (WepGroup *)&D_80162978[D_8015169C];
    if (!t->frame) {
        n = (WepTask *)&D_80162978[battle_task_start(wep4_dust_rise_task)];
        n->group.group = t->group;
        t->group++;
        n = (WepTask *)&D_80162978[battle_task_start(wep4_dust2_task)];
        n->group.group = t->group;
        t->group++;
        n = (WepTask *)&D_80162978[battle_task_start(wep4_dust_task)];
        n->group.group = t->group;
        t->group++;
    }
    if (t->frame == 92) {
        total = 0;
        p.vx = wep4_attacker_pos.vx - 3000;
        p.vy = wep4_attacker_pos.vy + 200;
        p.vz = wep4_attacker_pos.vz + 200;
        do {
            n = (WepTask *)&D_80162978[battle_task_start(wep4_slab3_task)];
            w = (rand() % 500 + 400) & ~1;
            if (total + w > 6000)
                w = 6002 - total;
            n->slab.width = w;
            n->slab.pos.vx = p.vx + (w >> 1);
            n->slab.pos.vy = p.vy;
            n->slab.pos.vz = p.vz;
            p.vx += w;
            total += w;
            n->slab.hold = rand() % 8 + 20;
            n->slab.shrink = n->slab.width / (30 - n->slab.hold);
        } while (total < 6000);
        total = 0;
        p.vx = wep4_attacker_pos.vx - 2800;
        p.vy = wep4_attacker_pos.vy + 300;
        p.vz = wep4_attacker_pos.vz + 300;
        do {
            n = (WepTask *)&D_80162978[battle_task_start(wep4_slab2_task)];
            w = (rand() % 300 + 200) & ~1;
            if (total + w > 5600)
                w = 5602 - total;
            n->slab.width = w;
            n->slab.pos.vx = p.vx + (w >> 1);
            n->slab.pos.vy = p.vy;
            n->slab.pos.vz = p.vz;
            p.vx += w;
            n->slab.hold = rand() % 6 + 18;
            n->slab.shrink = n->slab.width / (26 - n->slab.hold);
            total += w;
        } while (total < 5600);
        total = 0;
        p.vx = wep4_attacker_pos.vx - 2600;
        p.vy = wep4_attacker_pos.vy + 300;
        p.vz = wep4_attacker_pos.vz + 100;
        do {
            n = (WepTask *)&D_80162978[battle_task_start(wep4_slab_task)];
            w = (rand() % 220 + 180) & ~1;
            if (total + w > 5200)
                w = 5202 - total;
            n->slab.width = w;
            n->slab.pos.vx = p.vx + (w >> 1);
            n->slab.pos.vy = p.vy;
            n->slab.pos.vz = p.vz;
            p.vx += w;
            n->slab.hold = rand() % 6 + 18;
            n->slab.shrink = n->slab.width / (26 - n->slab.hold);
            total += w;
            a = rand() % 160 + 60;
            if (wep4_attacker_pos.vx > p.vx)
                n->slab.drift = a;
            else
                n->slab.drift = -a;
        } while (total < 5200);
    }
    if (t->frame == 126) {
        /* locals reused as the game's registers are: total the size, w the spread, a the scale */
        total = 0x2A1A;
        /* the actors 0 to count-1, not the targets themselves */
        for (i = 0; i < wep4_target_count; i++) {
            n = (WepTask *)&D_80162978[battle_task_start(wep4_stone_task)];
            battle_bone_position(i, D_801518E4[i].bone[0], &n->stone.pos);
            w = D_801518E4[i].size * 3;
            n->stone.pos.vx += rand() % (w * 2) - w;
            n->stone.pos.vy = 0;
            n->stone.pos.vz += rand() % (w * 2) - w;
            n->stone.turn = rand() % 4096;
            w = rand() % 20 + 10;
            if (n->stone.turn & 1)
                n->stone.spin = w;
            else
                n->stone.spin = -w;
            w = rand() % 1536 + 0xC00;
            a = total * w >> 12;
            n->stone.height = 0;
            n->stone.scale = a;
            n->stone.rise = a / 2;
            n->stone.delay = rand() % 6;
        }
        count = 6 - i;
        for (i = 0; i < count; i++) {
            n = (WepTask *)&D_80162978[battle_task_start(wep4_stone_task)];
            n->stone.pos = wep4_attacker_pos;
            n->stone.pos.vx += rand() % 5500 - 2750;
            n->stone.pos.vy = 0;
            n->stone.pos.vz += rand() % 3000 - 1500;
            n->stone.turn = rand() % 4096;
            w = rand() % 20 + 10;
            if (n->stone.turn & 1)
                n->stone.spin = w;
            else
                n->stone.spin = -w;
            w = rand() % 1536 + 0xC00;
            a = total * w >> 12;
            n->stone.height = 0;
            n->stone.scale = a;
            n->stone.rise = a / 2;
            n->stone.delay = rand() % 6;
        }
    }
    if (t->frame >= 128 && t->frame <= 132) {
        /* total the spread, w the range, a the kind, count its scale */
        total = 3000;
        w = 6000;
        for (i = 0; i < 10; i++) {
            a = rand() % 3;
            r = (WepTask *)&D_80162978[battle_task_start(wep4_rock_task)];
            r->rock.pos = wep4_attacker_pos;
            r->rock.pos.vx += rand() % w - total;
            r->rock.pos.vy = -(rand() % (total >> 2) + 450);
            r->rock.pos.vz += rand() % w - total;
            r->rock.vy = -(rand() % 350 + 190);
            r->rock.gravity = rand() % 32 + 18;
            r->rock.pos.pad = r->rock.rx = r->rock.rz = rand() % 4096;
            r->rock.rx_speed = rand() % 180 + 96;
            r->rock.rz_speed = rand() % 200 + 78;
            count = (wep4_rock_scales[a] << 12) / wep4_rock_sizes[a];
            r->rock.scale = count * (rand() % 3072 + 0x500) >> 12;
            r->rock.kind = a;
            r->rock.fade = (r->rock.life = rand() % 10 + 12) - 6;
        }
    }
    if (t->frame == 128) {
        for (i = 0; i < wep4_target_count; i++) {
            total = wep4_target_list[i];
            r = (WepTask *)&D_80162978[battle_task_start(wep4_lift_task)];
            r->lift.actor = total;
        }
    }
    if (t->frame == 124)
        battle_fade_in(1);
    if (t->frame == 125)
        battle_fade_out(4);
    if (t->frame == 1)
        battle_sound(0x20, battle_pan_of(&wep4_attacker_pos), 0x18C);
    if (t->frame == 92)
        battle_sound(0x20, battle_pan_of(&wep4_attacker_pos), 0x130);
    if (t->frame == 126)
        battle_sound(0x20, battle_pan_of(&wep4_targets_middle), 0x176);
    if (t->frame >= 160) {
        t->state = -1;
        D_800FAFDC = 0;
    }
    t->frame++;
}

void wep4_aim_task(void)
{
    SVECTOR unused; /* takes 8 bytes of the game's frame */

    D_80162978[D_8015169C].t.state = -1;
    D_80162978[battle_task_start(wep4_main_task)].s.x1C = 0;
    battle_targets_middle(wep4_targets, &wep4_targets_middle);
}

void wep4_begin(int targets, int attacker)
{
    int i;

    wep4_flip = (int *)&D_80162978[battle_task_start(wep4_flip_task)];
    battle_queue_tim(wep4_texture, 0, 0, 0);
    battle_task_start(wep4_aim_task);
    wep4_targets = targets;
    wep4_target_count = 0;
    for (i = 0; i < 10; i++) {
        if (targets >> i & 1) {
            wep4_target_list[wep4_target_count] = i;
            wep4_target_count++;
        }
    }
    wep4_attacker = attacker;
    D_800FAFDC = 1;
}
