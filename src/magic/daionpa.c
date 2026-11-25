/* MAGIC/DAIONPA.BIN: 0x801B0000-0x801B0E98, then its texture, models and sprite sets. A sound wave: for 20 frames the
 * attacker throws out rings toward the targets' middle while the scene fogs over, a flat ring swells over the screen,
 * then at each target a ring grows and puffs burst around it before the hit. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(int x, int y);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */

/* The wave's task: the attacker's mouth and the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR mid;
} DaionpaWave;

/* A ring (sprites) flying on, or a puff at a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short kind; /* its sprite set */
    short ry;
    short x18;
} DaionpaPuff;

/* A ring growing at a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} DaionpaRing;

extern unsigned char daionpa_texture[]; /* the texture */
extern BattleSpriteSet daionpa_puff_set; /* the puffs */
extern unsigned char *daionpa_puff_sprites[6];
extern BattleDraw daionpa_target_ring_draw; /* the ring at a target */
extern SVECTOR daionpa_target_ring_rot;
extern short daionpa_screen_ring_fade; /* the flat ring's fade */
extern VECTOR daionpa_screen_ring_scale;
extern BattleDraw daionpa_screen_ring_draw; /* the flat ring */
extern BattleSpriteSet daionpa_ring_set; /* the flying rings */
extern unsigned char *daionpa_ring_sprites[7];
extern long daionpa_geom_x, daionpa_geom_y; /* the screen's centre, kept */
extern unsigned char daionpa_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *daionpa_packet; /* the next free packet */
extern int daionpa_targets; /* the targets */

void daionpa_ring_task(void);
void daionpa_begin(int targets, int attacker);

void daionpa_start(int targets, int attacker)
{
    daionpa_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void daionpa_flip_task(void)
{
    DaionpaRing *t = (DaionpaRing *)&D_80162978[D_8015169C];

    daionpa_packet = daionpa_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff at a target: drifts while its sprites play once. */
void daionpa_puff_task(void)
{
    DaionpaPuff *p = (DaionpaPuff *)&D_80162978[D_8015169C];

    battle_place_scaled(&p->pos, 0x1800, 0);
    daionpa_puff_set.frame = p->frame;
    daionpa_puff_set.data = daionpa_puff_sprites[p->kind];
    daionpa_packet = battle_draw_sprite_set(&daionpa_puff_set, D_801517C0->ot, 12, daionpa_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == ((int *)daionpa_puff_sprites[p->kind])[1])
        p->state = -1;
}

/* A ring growing at a target for 15 frames, brightening. */
void daionpa_target_ring_task(void)
{
    DaionpaRing *t = (DaionpaRing *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;
    int shade;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 600 + 0x800;
    RotMatrixYXZ(&daionpa_target_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    daionpa_target_ring_draw.shade = shade;
    daionpa_packet = battle_draw_part(&daionpa_target_ring_draw, D_801517C0->ot, 12, daionpa_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The flat ring over the screen's centre: stretches for 30 frames, fading in, then out from frame 23. */
void daionpa_screen_ring_task(void)
{
    DaionpaRing *t = (DaionpaRing *)&D_80162978[D_8015169C];
    MATRIX m, unused; /* the game's frame has 32 bytes no code uses */
    SVECTOR r;
    int shade;

    ReadGeomOffset(&daionpa_geom_x, &daionpa_geom_y);
    SetGeomOffset(160, 100);
    daionpa_screen_ring_scale.vy = t->frame * 300 + 0x2000;
    r.vx = 0x400;
    r.vy = t->frame << 5;
    r.vz = 0;
    RotMatrix(&r, &m);
    ScaleMatrix(&m, &daionpa_screen_ring_scale);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 8000;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = 0x1000 - (daionpa_screen_ring_fade << 8);
    daionpa_screen_ring_draw.shade = shade;
    daionpa_packet = battle_draw_part(&daionpa_screen_ring_draw, D_801517C0->ot, 12, daionpa_packet);
    SetGeomOffset(daionpa_geom_x, daionpa_geom_y);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        daionpa_screen_ring_fade++;
    if (t->frame >= 23)
        daionpa_screen_ring_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A ring thrown from the attacker at the targets' middle: 20 frames, dimming from frame 12. */
#ifdef NON_MATCHING
/* One instruction: the game keeps the frame it tested in a second register, this C reloads it (a dozen forms tried). */
void daionpa_ring_task(void)
{
    DaionpaPuff *p = (DaionpaPuff *)&D_80162978[D_8015169C];
    MATRIX m, rm;
    SVECTOR r;
    VECTOR flag; /* 16 bytes in the game's frame, though RotTrans writes one word */
    short i;
    unsigned char c;

    r.vy = 0;
    r.vx = 0;
    r.vz = p->frame << 8;
    for (i = 0; i < 3; i++)
        m.m[i][0] = m.m[i][1] = m.m[i][2] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&p->pos, (VECTOR *)m.t, (long *)&flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1400;
    RotMatrixYXZ(&r, &rm);
    MulMatrix(&m, &rm);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (p->frame >= 12)
        c = 20 - p->frame;
    else
        c = 8;
    daionpa_ring_set.data = daionpa_ring_sprites[p->kind];
    daionpa_ring_set.r = daionpa_ring_set.g = daionpa_ring_set.b = c << 4;
    daionpa_packet = battle_draw_sprite_set(&daionpa_ring_set, D_801517C0->ot, 12, daionpa_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == 20)
        p->state = -1;
}
#else
INCLUDE_ASM("asm/magic/daionpa/nonmatchings/daionpa", daionpa_ring_task);
#endif

/* The wave: two rings a frame for 20 frames, the flat ring at 30, a ring at each target at 54, puffs 57-63, the hits
 * at 60; clears the fog at 70. */
void daionpa_wave_task(void)
{
    DaionpaWave *w = (DaionpaWave *)&D_80162978[D_8015169C];
    DaionpaPuff *p;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short i, j, a;

    if (D_80062D98)
        return;
    if (w->frame < 20) {
        for (i = 0; i < 2; i++) {
            p = (DaionpaPuff *)&D_80162978[battle_task_start(daionpa_ring_task)];
            p->pos.vx = w->pos.vx;
            p->pos.vy = w->pos.vy;
            p->pos.vz = w->pos.vz;
            p->vel.vx = (w->mid.vx - w->pos.vx) / 15;
            p->vel.vy = (w->mid.vy - w->pos.vy) / 15;
            p->vel.vz = (w->mid.vz - w->pos.vz) / 15;
            a = rand() % 4096;
            v.vx = (unsigned)(rcos(a) * 25) >> 10;
            v.vy = (unsigned)(rsin(a) * 25) >> 10;
            v.vz = 0;
            r.vz = 0;
            r.vx = 0;
            r.vy = p->ry = ratan2(w->mid.vx - w->pos.vx, w->mid.vz - w->pos.vz);
            RotMatrixYXZ(&r, &m);
            m.t[0] = p->vel.vx;
            m.t[1] = p->vel.vy;
            m.t[2] = p->vel.vz;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &p->vel, &flag);
            p->kind = rand() % 7;
        }
    }
    if (w->frame == 30) {
        battle_task_start(daionpa_screen_ring_task);
        battle_play_effect_at_actor(0xF6, -1, 0x40);
    }
    if (w->frame == 54) {
        for (i = 0; i < 10; i++)
            if ((daionpa_targets >> i) & 1) {
                p = (DaionpaPuff *)&D_80162978[battle_task_start(daionpa_target_ring_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &p->pos);
            }
        battle_play_effect_at_actor(0x189, -1, 0x40);
    }
    if (w->frame >= 57 && w->frame < 64) {
        for (i = 0; i < 10; i++) {
            if (!((daionpa_targets >> i) & 1))
                continue;
            for (j = 0; j < 2; j++) {
                p = (DaionpaPuff *)&D_80162978[battle_task_start(daionpa_puff_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &p->pos);
                p->pos.vx += rand() % 1200 - 600;
                p->pos.vy += rand() % 1200 - 600;
                p->pos.vz += rand() % 1200 - 600;
                p->kind = rand() % 6;
                p->x18 = rand() % 3 * 0x800 + 0x1000;
                a = rand() % 4096;
                v.vx = (unsigned)(rcos(a) * 15) >> 10;
                v.vy = (unsigned)(rsin(a) * 15) >> 10;
                v.vz = 0;
                r.vz = 0;
                r.vx = 0;
                r.vy = rand() % 4096;
                RotMatrixYXZ(&r, &m);
                m.t[0] = m.t[1] = m.t[2] = 0;
                SetRotMatrix(&m);
                SetTransMatrix(&m);
                RotTransSV(&v, &p->vel, &flag);
            }
        }
    }
    if (w->frame == 60)
        for (i = 0; i < 10; i++)
            if ((daionpa_targets >> i) & 1)
                battle_queue_target_hit(i);
    if (++w->frame == 70) {
        battle_ease_start(0, 10);
        w->state = -1;
    }
}

void daionpa_begin(int targets, int attacker)
{
    DaionpaWave *w;

    battle_task_start(daionpa_flip_task);
    daionpa_targets = targets;
    battle_queue_tim(daionpa_texture, 0, 0, 0);
    w = (DaionpaWave *)&D_80162978[battle_task_start(daionpa_wave_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &w->pos);
    battle_targets_middle(targets, &w->mid);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x118, attacker, 0);
    battle_ease_start(0xF00, 10);
    D_800F5B70 = 0;
    D_800F5B71 = 0;
    D_800F5B72 = 0x20;
}
