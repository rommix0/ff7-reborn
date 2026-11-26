/* MAGIC/JAMMER.BIN: 0x801B0000-0x801B0BB0, then its texture, models and sprite sets to 0x801D12D8, its packet buffers
 * to the end. Daionpa's rings, one target at a time: the attacker's bone 9 throws a ring a frame at the target for 20
 * frames (sound 0x11E at the attacker), a ring grows at it at 24 (sound 0x189), puffs burst round it 25-35, the hit at
 * 30. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} JammerWave;

/* A ring (sprites) flying on, or a puff at a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short kind; /* its sprite set */
    short ry;
    short x18;
} JammerPuff;

/* A target's task: pos the attacker's bone 9, at the target's hit bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR at;
    short pad14[4];
    short target, attacker;
} JammerTask;

/* A ring growing at a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} JammerRing;

extern unsigned char jammer_texture[]; /* the texture */
extern BattleSpriteSet jammer_puff_set; /* the puffs */
extern unsigned char *jammer_puff_sprites[6];
extern BattleDraw jammer_target_ring_draw; /* the ring at a target */
extern SVECTOR jammer_target_ring_rot;
extern BattleSpriteSet jammer_ring_set; /* the flying rings */
extern unsigned char *jammer_ring_sprites[7];
extern unsigned char jammer_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *jammer_packet; /* the next free packet */

void jammer_ring_task(void);
void jammer_begin(int targets, int attacker);

void jammer_start(int targets, int attacker)
{
    jammer_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void jammer_flip_task(void)
{
    JammerRing *t = (JammerRing *)&D_80162978[D_8015169C];

    jammer_packet = jammer_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff at a target: drifts while its sprites play once. */
void jammer_puff_task(void)
{
    JammerPuff *p = (JammerPuff *)&D_80162978[D_8015169C];

    battle_place_scaled(&p->pos, 0x1800, 0);
    jammer_puff_set.frame = p->frame;
    jammer_puff_set.data = jammer_puff_sprites[p->kind];
    jammer_packet = battle_draw_sprite_set(&jammer_puff_set, D_801517C0->ot, 12, jammer_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == ((int *)jammer_puff_sprites[p->kind])[1])
        p->state = -1;
}

/* A ring growing at a target for 15 frames, brightening. */
void jammer_target_ring_task(void)
{
    JammerRing *t = (JammerRing *)&D_80162978[D_8015169C];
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
    RotMatrixYXZ(&jammer_target_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    jammer_target_ring_draw.shade = shade;
    jammer_packet = battle_draw_part(&jammer_target_ring_draw, D_801517C0->ot, 12, jammer_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* A ring thrown from the attacker at the targets' middle: 20 frames, dimming from frame 12. */
#ifdef NON_MATCHING
/* One instruction: the game keeps the frame it tested in a second register, this C reloads it (as daionpa.c's twin). */
void jammer_ring_task(void)
{
    JammerPuff *p = (JammerPuff *)&D_80162978[D_8015169C];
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
    jammer_ring_set.data = jammer_ring_sprites[p->kind];
    jammer_ring_set.r = jammer_ring_set.g = jammer_ring_set.b = c << 4;
    jammer_packet = battle_draw_sprite_set(&jammer_ring_set, D_801517C0->ot, 12, jammer_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == 20)
        p->state = -1;
}
#else
INCLUDE_ASM("asm/magic/jammer/nonmatchings/jammer", jammer_ring_task);
#endif

/* A target's: a ring a frame thrown from the attacker at it for 20 frames, a ring at it at 24 (sound 0x189), puffs
 * 25-35, the hit at 30; 50 frames. */
void jammer_target_task(void)
{
    BattleTask *tasks = D_80162978;
    JammerTask *t = (JammerTask *)&tasks[D_8015169C];
    JammerPuff *p;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short j, a;

    if (D_80062D98)
        return;
    if (t->frame < 20) {
        p = (JammerPuff *)&tasks[battle_task_start(jammer_ring_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        p->vel.vx = (t->at.vx - t->pos.vx) / 15;
        p->vel.vy = (t->at.vy - t->pos.vy) / 15;
        p->vel.vz = (t->at.vz - t->pos.vz) / 15;
        a = rand() % 4096;
        v.vx = (unsigned)(rcos(a) * 15) >> 10;
        v.vy = (unsigned)(rsin(a) * 15) >> 10;
        v.vz = 0;
        r.vz = 0;
        r.vx = 0;
        r.vy = p->ry = ratan2(t->at.vx - t->pos.vx, t->at.vz - t->pos.vz);
        RotMatrixYXZ(&r, &m);
        m.t[0] = p->vel.vx;
        m.t[1] = p->vel.vy;
        m.t[2] = p->vel.vz;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &p->vel, &flag);
        p->kind = rand() % 7;
    }
    if (t->frame == 24) {
        p = (JammerPuff *)&D_80162978[battle_task_start(jammer_target_ring_task)];
        p->pos.vx = t->at.vx;
        p->pos.vy = t->at.vy;
        p->pos.vz = t->at.vz;
        battle_play_effect_at_actor(0x189, t->target, 0);
    }
    if (t->frame >= 25 && t->frame < 36) {
        for (j = 0; j < 2; j++) {
            p = (JammerPuff *)&D_80162978[battle_task_start(jammer_puff_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &p->pos);
            p->pos.vx += rand() % 1200 - 600;
            p->pos.vy += rand() % 1200 - 600;
            p->pos.vz += rand() % 1200 - 600;
            p->kind = rand() % 3;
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
    if (t->frame == 30)
        battle_queue_target_hit(t->target);
    if (++t->frame == 50)
        t->state = -1;
}

void jammer_target(int target, int attacker)
{
    JammerTask *t = (JammerTask *)&D_80162978[battle_task_start(jammer_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->at);
    t->target = target;
    t->attacker = attacker;
    battle_play_effect_at_actor(0x11E, attacker, 0);
}

void jammer_begin(int targets, int attacker)
{
    battle_task_start(jammer_flip_task);
    battle_queue_tim(jammer_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, jammer_target);
}
