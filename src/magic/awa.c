/* MAGIC/AWA.BIN: 0x801B0000-0x801B11DC, then its models, sprites and textures. From the attacker a spray of
 * bubbles runs to each target, 4 frames apart; a wave rolls along it, drops burst round the target and a ripple
 * spreads there, the fog going blue; sound 0x11F at the attacker, the hit at frame 60. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);

/* A target's task: the spray from the attacker's bone 8 to the target's bone 0, 70 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} AwaShot;

/* The spray: bubbles born at pos, which moves by vel a frame, fanned out along angle. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle, pad16, pad18;
    short spread;
} AwaSpray;

/* The wave rolling along the spray. */
typedef struct {
    short state, frame;
    SVECTOR pos, rot;
    short pad14[2];
    short length, spread;
} AwaWave;

/* A drop bursting, and the ripple at the target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[5];
    short phase, x18;
} AwaDrop;

typedef union {
    AwaSpray spray;
    AwaWave wave;
    AwaDrop drop;
} AwaTask;

/* A bubble of the spray's pool. */
typedef struct {
    short used, dist, angle, age;
} AwaBubble;

extern unsigned char awa_wave_model[]; /* the wave's model */
extern unsigned char awa_texture[]; /* the texture */
extern int awa_drop_frames; /* the drop's frame count, in its sprite file */
extern BattleSpriteSet awa_drop; /* the drop */
extern short awa_ripple_grey; /* the ripple's grey */
extern short awa_ripple_scale; /* its scale */
extern struct {
    unsigned char *data;
    unsigned char rgbc[4];
    unsigned short frame, clut;
} awa_bubble; /* a bubble: a BattleSpriteSet whose grey is set */
extern short awa_wave_shade; /* the wave's shade, /16 */
extern VECTOR awa_wave_scale; /* its scale */
extern BattleDraw awa_wave_draw; /* the wave */
extern AwaBubble awa_bubbles[200];
extern unsigned char awa_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *awa_packet; /* the next free packet */

void awa_draw_ripple(short amp, short phase, short step, short grey);
void awa_draw_bubbles(AwaSpray *t);
void awa_begin(int targets, int attacker);

void awa_start(int targets, int attacker)
{
    awa_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void awa_flip_task(void)
{
    AwaShot *t = (AwaShot *)&D_80162978[D_8015169C];

    awa_packet = (POLY_FT4 *)awa_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void awa_drop_task(void)
{
    AwaDrop *t = (AwaDrop *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1000, 0);
    awa_drop.frame = t->frame;
    awa_packet = battle_draw_sprite_set(&awa_drop, D_801517C0->ot, 12, awa_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= awa_drop_frames)
        t->state = -1;
}

/* Registers: the game keeps i x 240 and (i + 1) x 240 in s5/s0 and divides copies; this C the other way round. */
#ifdef NON_MATCHING
/* The ripple: a ring of 32 quads, its edge waving by amp along phase. */
void awa_draw_ripple(short amp, short phase, short step, short grey)
{
    SVECTOR v[4];
    long z, pz, flag;
    POLY_FT4 *p;
    int rgbc;
    unsigned short tpage, clut;
    short i;
    int a, b, x0, x1;

    rgbc = 0x2E000000 | grey << 16 | grey << 8 | grey;
    tpage = GetTPage(0, 1, 0x340, 0);
    clut = GetClut(0x80, 0x1E4);
    p = awa_packet;
    for (i = 0; i < 32; i++) {
        a = rsin(phase + i * step) * amp >> 12;
        b = rsin(phase + (i + 1) * step) * amp >> 12;
        x0 = i * 240;
        x1 = (i + 1) * 240;
        v[0].vx = a - 120;
        v[1].vx = a + 120;
        v[2].vx = b - 120;
        v[3].vx = b + 120;
        v[0].vy = v[1].vy = x0 / 32 - 120;
        v[2].vy = v[3].vy = x1 / 32 - 120;
        v[0].vx <<= 3;
        v[1].vx <<= 3;
        v[2].vx <<= 3;
        v[3].vx <<= 3;
        v[0].vy <<= 3;
        v[1].vy <<= 3;
        v[2].vy <<= 3;
        v[3].vy <<= 3;
        v[0].vz = v[1].vz = v[2].vz = v[3].vz = 0;
        z = RotTransPers4(&v[0], &v[1], &v[2], &v[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2,
                          (long *)&p->x3, &pz, &flag);
        if (z <= 0)
            continue;
        p->tag = 0x09000000;
        p->u0 = p->u2 = 0;
        p->u1 = p->u3 = 0xF0;
        *(int *)&p->r0 = rgbc;
        p->v0 = p->v1 = x0 / 32;
        p->v2 = p->v3 = x1 / 32;
        p->tpage = tpage;
        p->clut = clut;
        p->tag = (p->tag & 0xFF000000) | (D_801517C0->ot[z >> 2] & 0xFFFFFF);
        D_801517C0->ot[z >> 2] = (D_801517C0->ot[z >> 2] & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p++;
    }
    awa_packet = p;
}
#else
INCLUDE_ASM("asm/magic/awa/nonmatchings/awa", awa_draw_ripple);
#endif

void awa_ripple_task(void)
{
    AwaDrop *t = (AwaDrop *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, awa_ripple_scale, -1000);
    awa_draw_ripple(8, t->phase, 0x100, awa_ripple_grey);
    t->phase += 0x100;
    if (D_80062D98)
        return;
    if (t->frame < 15)
        awa_ripple_grey += 16;
    if (t->frame > 32) {
        awa_ripple_scale -= 300;
        awa_ripple_grey -= 30;
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A free bubble of the pool, marked used, its age 0; 0 if none. */
AwaBubble *awa_new_bubble(void)
{
    short i;

    for (i = 0; i < 200; i++) {
        if (!awa_bubbles[i].used) {
            awa_bubbles[i].used = 1;
            awa_bubbles[i].age = 0;
            return &awa_bubbles[i];
        }
    }
    return 0;
}

/* Two registers: the game loads the CLUT pointer after 0x66666667 and copies the age before comparing it. */
#ifdef NON_MATCHING
void awa_draw_bubbles(AwaSpray *t)
{
    SVECTOR rot, v;
    MATRIX m;
    long flag[3];
    short i;
    int shade;
    unsigned char *rgb;

    rot.vx = rot.vz = 0;
    rot.vy = t->angle;
    rgb = awa_bubble.rgbc;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = m.t[1] = m.t[2] = 0;
    for (i = 0; i < 200; i++) {
        if (!awa_bubbles[i].used)
            continue;
        v.vx = rcos(awa_bubbles[i].angle) * awa_bubbles[i].dist * awa_bubbles[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vy = rsin(awa_bubbles[i].angle) * awa_bubbles[i].dist * awa_bubbles[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vz = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, flag);
        v.vx += t->pos.vx + t->vel.vx * awa_bubbles[i].age;
        v.vy += t->pos.vy + t->vel.vy * awa_bubbles[i].age;
        v.vz += t->pos.vz + t->vel.vz * awa_bubbles[i].age;
        if (awa_bubbles[i].age > 16)
            shade = 25 - awa_bubbles[i].age;
        else
            shade = 8;
        battle_place_scaled(&v, (short)(awa_bubbles[i].age * 64 + 0x800), 0);
        rgb[0] = rgb[1] = rgb[2] = shade * 16;
        awa_packet = battle_draw_sprite_set((BattleSpriteSet *)(rgb - 4), D_801517C0->ot, 12, awa_packet);
    }
}
#else
INCLUDE_ASM("asm/magic/awa/nonmatchings/awa", awa_draw_bubbles);
#endif

void awa_spray_task(void)
{
    AwaSpray *t = (AwaSpray *)&D_80162978[D_8015169C];
    AwaBubble *b;
    short i, n;

    awa_draw_bubbles(t);
    if (D_80062D98)
        return;
    t->spread += 8;
    if (t->frame >= 1 && t->frame <= 24) {
        for (i = 0; i < 4; i++) {
            b = awa_new_bubble();
            if (!b)
                continue;
            b->dist = rand() % 800;
            b->angle = rand() % 4096;
        }
    }
    for (i = 0, n = 0; i < 200; i++) {
        if (!awa_bubbles[i].used)
            continue;
        awa_bubbles[i].angle -= 0x80;
        if (++awa_bubbles[i].age == 25)
            awa_bubbles[i].used = 0;
        n++;
    }
    if (++t->frame >= 26 && !n)
        t->state = -1;
}

void awa_wave_task(void)
{
    AwaWave *t = (AwaWave *)&D_80162978[D_8015169C];
    MATRIX m, cm;

    t->rot.vx = -t->frame << 7;
    RotMatrixYXZ(&t->rot, &m);
    awa_wave_scale.vy = t->length;
    awa_wave_scale.vx = awa_wave_scale.vz = (t->spread + 0x100) * 26;
    ScaleMatrix(&m, &awa_wave_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    awa_wave_draw.shade = awa_wave_shade << 4;
    awa_packet = (POLY_FT4 *)battle_draw_part(&awa_wave_draw, D_801517C0->ot, 12, (unsigned int *)awa_packet);
    if (D_80062D98)
        return;
    t->spread += 8;
    if (t->frame < 8)
        awa_wave_shade++;
    if (t->frame >= 38)
        awa_wave_shade--;
    if (++t->frame == 45)
        t->state = -1;
}

void awa_target_task(void)
{
    AwaShot *t = (AwaShot *)&D_80162978[D_8015169C];
    AwaTask *n;
    SVECTOR v;
    short angle;

    if (D_80062D98)
        return;
    if (!t->frame) {
        angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n = (AwaTask *)&D_80162978[battle_task_start(awa_spray_task)];
        n->spray.pos.vx = t->from.vx;
        n->spray.pos.vy = t->from.vy;
        n->spray.pos.vz = t->from.vz;
        n->spray.vel.vx = (t->to.vx - t->from.vx) / 20;
        n->spray.vel.vy = 0;
        n->spray.vel.vz = (t->to.vz - t->from.vz) / 20;
        n->spray.spread = 0;
        n->spray.angle = angle;
        n = (AwaTask *)&D_80162978[battle_task_start(awa_wave_task)];
        n->wave.pos.vx = t->from.vx;
        n->wave.pos.vy = t->from.vy;
        n->wave.pos.vz = t->from.vz;
        n->wave.rot.vz = 0x400;
        n->wave.rot.vy = angle - 0x400;
        v.vx = t->to.vx - t->from.vx;
        v.vz = t->to.vz - t->from.vz;
        n->wave.length = (short)SquareRoot0(v.vx * v.vx + v.vz * v.vz) * 5376 / 2800;
        n->wave.spread = 0;
    }
    if (t->frame == 60)
        battle_queue_target_hit(t->target);
    if (t->frame == 30) {
        n = (AwaTask *)&D_80162978[battle_task_start(awa_ripple_task)];
        n->drop.pos.vx = t->to.vx;
        n->drop.pos.vy = t->to.vy;
        n->drop.pos.vz = t->to.vz;
        n->drop.phase = n->drop.x18 = 0;
        D_800F5B70.r = D_800F5B70.g = 0;
        D_800F5B70.b = 0x20;
        battle_ease_start(0x1000, 10);
    }
    if (t->frame >= 21 && t->frame <= 39) {
        n = (AwaTask *)&D_80162978[battle_task_start(awa_drop_task)];
        n->drop.pos.vx = t->to.vx + rand() % 1400 - 700;
        n->drop.pos.vy = t->to.vy + rand() % 1400 - 700;
        n->drop.pos.vz = t->to.vz + rand() % 1400 - 700;
    }
    if (++t->frame == 70) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void awa_target(int target, int attacker)
{
    AwaShot *t = (AwaShot *)&D_80162978[battle_task_start(awa_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void awa_begin(int targets, int attacker)
{
    short i;

    battle_task_start(awa_flip_task);
    battle_queue_tim(awa_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, awa_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x11F, attacker, 0x40);
    for (i = 0; i < 200; i++)
        awa_bubbles[i].used = 0;
}
