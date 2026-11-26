/* MAGIC/JAMMER2.BIN: 0x801B0000-0x801B0E84, then its texture, models and sprite sets to 0x801D5130, its packet
 * buffers to the end. Daionpa's sound wave from the attacker's bone 9 (sound 0x11E): two rings a frame for 20 frames
 * toward the targets' middle while the scene fogs over, a flat ring swells over the screen at 30, at 54 a ring at each
 * target (sound 0x189), puffs 57-63, the hits at 60, the fog clears at 70. GCC 2.6.3, ASPSX 2.21, -G0. */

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
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */

/* The wave's task: the attacker's mouth and the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR mid;
} Jammer2Wave;

/* A ring (sprites) flying on, or a puff at a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short kind; /* its sprite set */
    short ry;
    short x18;
} Jammer2Puff;

/* A ring growing at a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} Jammer2Ring;

extern unsigned char jammer2_texture[]; /* the texture */
extern BattleSpriteSet jammer2_puff_set; /* the puffs */
extern unsigned char *jammer2_puff_sprites[6];
extern BattleDraw jammer2_target_ring_draw; /* the ring at a target */
extern SVECTOR jammer2_target_ring_rot;
extern short jammer2_screen_ring_fade; /* the flat ring's fade */
extern VECTOR jammer2_screen_ring_scale;
extern BattleDraw jammer2_screen_ring_draw; /* the flat ring */
extern BattleSpriteSet jammer2_ring_set; /* the flying rings */
extern unsigned char *jammer2_ring_sprites[7];
extern short jammer2_geom_x, jammer2_geom_y; /* the screen's centre, kept: longs, read back as their low halves */
extern unsigned char jammer2_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *jammer2_packet; /* the next free packet */
extern int jammer2_targets; /* the targets */

void jammer2_ring_task(void);
void jammer2_begin(int targets, int attacker);

void jammer2_start(int targets, int attacker)
{
    jammer2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void jammer2_flip_task(void)
{
    Jammer2Ring *t = (Jammer2Ring *)&D_80162978[D_8015169C];

    jammer2_packet = jammer2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff at a target: drifts while its sprites play once. */
void jammer2_puff_task(void)
{
    Jammer2Puff *p = (Jammer2Puff *)&D_80162978[D_8015169C];

    battle_place_scaled(&p->pos, 0x1800, -500);
    jammer2_puff_set.frame = p->frame;
    jammer2_puff_set.data = jammer2_puff_sprites[p->kind];
    jammer2_packet = battle_draw_sprite_set(&jammer2_puff_set, D_801517C0->ot, 12, jammer2_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == ((int *)jammer2_puff_sprites[p->kind])[1])
        p->state = -1;
}

/* A ring growing at a target for 15 frames, brightening. */
void jammer2_target_ring_task(void)
{
    Jammer2Ring *t = (Jammer2Ring *)&D_80162978[D_8015169C];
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
    RotMatrixYXZ(&jammer2_target_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    jammer2_target_ring_draw.shade = shade;
    jammer2_packet = battle_draw_part(&jammer2_target_ring_draw, D_801517C0->ot, 12, jammer2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The flat ring over the screen's centre: stretches for 30 frames, fading in, then out from frame 23. */
void jammer2_screen_ring_task(void)
{
    Jammer2Ring *t = (Jammer2Ring *)&D_80162978[D_8015169C];
    MATRIX m, unused; /* the game's frame has 32 bytes no code uses */
    SVECTOR r;
    int shade;

    ReadGeomOffset((long *)&jammer2_geom_x, (long *)&jammer2_geom_y);
    SetGeomOffset(160, 100);
    jammer2_screen_ring_scale.vy = t->frame * 300 + 0x2000;
    r.vx = 0x400;
    r.vy = t->frame << 5;
    r.vz = 0;
    RotMatrix(&r, &m);
    ScaleMatrix(&m, &jammer2_screen_ring_scale);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 8000;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = 0x1000 - (jammer2_screen_ring_fade << 9);
    jammer2_screen_ring_draw.shade = shade;
    jammer2_packet = battle_draw_part(&jammer2_screen_ring_draw, D_801517C0->ot, 12, jammer2_packet);
    SetGeomOffset(jammer2_geom_x, jammer2_geom_y);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        jammer2_screen_ring_fade++;
    if (t->frame >= 23)
        jammer2_screen_ring_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A ring thrown from the attacker at the targets' middle: 20 frames, dimming from frame 12. */
#ifdef NON_MATCHING
/* One instruction: the game keeps the frame it tested in a second register, this C reloads it (as daionpa.c's twin). */
void jammer2_ring_task(void)
{
    Jammer2Puff *p = (Jammer2Puff *)&D_80162978[D_8015169C];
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
    jammer2_ring_set.data = jammer2_ring_sprites[p->kind];
    jammer2_ring_set.r = jammer2_ring_set.g = jammer2_ring_set.b = c << 4;
    jammer2_packet = battle_draw_sprite_set(&jammer2_ring_set, D_801517C0->ot, 12, jammer2_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == 20)
        p->state = -1;
}
#else
INCLUDE_ASM("asm/magic/jammer2/nonmatchings/jammer2", jammer2_ring_task);
#endif

/* The wave: two rings a frame for 20 frames, the flat ring at 30, a ring at each target at 54, puffs 57-63, the hits
 * at 60; clears the fog at 70. */
void jammer2_wave_task(void)
{
    Jammer2Wave *w = (Jammer2Wave *)&D_80162978[D_8015169C];
    Jammer2Puff *p;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short i, j, a;

    if (D_80062D98)
        return;
    if (w->frame < 20) {
        for (i = 0; i < 2; i++) {
            p = (Jammer2Puff *)&D_80162978[battle_task_start(jammer2_ring_task)];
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
    if (w->frame == 30)
        battle_task_start(jammer2_screen_ring_task);
    if (w->frame == 54) {
        for (i = 0; i < 10; i++)
            if ((jammer2_targets >> i) & 1) {
                p = (Jammer2Puff *)&D_80162978[battle_task_start(jammer2_target_ring_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &p->pos);
            }
        battle_play_effect_at_actor(0x189, -1, 0x40);
    }
    if (w->frame >= 57 && w->frame < 64) {
        for (i = 0; i < 10; i++) {
            if (!((jammer2_targets >> i) & 1))
                continue;
            for (j = 0; j < 2; j++) {
                p = (Jammer2Puff *)&D_80162978[battle_task_start(jammer2_puff_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &p->pos);
                p->pos.vx += rand() % 1200 - 600;
                p->pos.vy += rand() % 1200 - 600;
                p->pos.vz += rand() % 1200 - 600;
                p->kind = rand() % 10;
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
            if ((jammer2_targets >> i) & 1)
                battle_queue_target_hit(i);
    if (++w->frame == 70) {
        battle_ease_start(0, 10);
        w->state = -1;
    }
}

void jammer2_begin(int targets, int attacker)
{
    Jammer2Wave *w;

    battle_task_start(jammer2_flip_task);
    jammer2_targets = targets;
    battle_queue_tim(jammer2_texture, 0, 0, 0);
    battle_play_effect_at_actor(0x11E, attacker, 0);
    w = (Jammer2Wave *)&D_80162978[battle_task_start(jammer2_wave_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &w->pos);
    battle_targets_middle(targets, &w->mid);
    battle_ease_start(0xF00, 10);
    D_800F5B70 = 0;
    D_800F5B71 = 0x20;
    D_800F5B72 = 0;
}
