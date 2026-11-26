/* MAGIC/HARI1000.BIN, 1000 Needles: 0x801B0000-0x801B0030 read-only data (two local initialisers), its code to
 * 0x801B1070, then its needle model, three textures, flipbooks and draw records, and the two packet buffers. On
 * each target (4 frames apart) 30 needles fly out of the attacker's hit bone in a cone toward the target over 8
 * frames, the target is hit on 8, and from 9 to 11 sparks burst round it while the needles bounce off and fall,
 * tumbling and fading out by frame 26. Effect 0x63 plays at the attacker.
 * GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* Every task here: a target's (pos the attacker's hit bone, to the target's), a needle (moving by to, turned by
 * spin and heading), a spark (scaled and pushed out by scale and dist). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;
    short scale;
    short dist;
    short heading;
    short spin;
    short target;
} Hari1000Task;

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char D_800FA6D4; /* the actor acting */

extern unsigned char hari1000_needle_model[]; /* the needle */
extern unsigned char hari1000_texture0[], hari1000_texture1[], hari1000_texture2[]; /* the textures */
extern BattleFlipbook hari1000_flare_book; /* the flare (nothing draws it) */
extern int D_801B4448; /* the spark's frames (its flipbook hari1000_spark_book +4) */
extern BattleSpriteSet hari1000_spark_sprites;
extern SVECTOR hari1000_flare_rot; /* the flare's turn */
extern BattleSpriteSet hari1000_flare_sprites;
extern VECTOR hari1000_needle_scale; /* the needle's scale */
extern unsigned char hari1000_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *hari1000_packet; /* the next free packet */

void hari1000_tipped_vector(short base, short range, SVECTOR *out);

/* The middle of the targets' hit bones; nothing here calls it. */
void hari1000_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random. */
void hari1000_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye; nothing here calls it. */
void hari1000_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hari1000_flip_task(void)
{
    Hari1000Task *t = (Hari1000Task *)&D_80162978[D_8015169C];

    hari1000_packet = hari1000_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A spark at the target, through its flipbook. */
void hari1000_spark_task(void)
{
    Hari1000Task *t = (Hari1000Task *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, t->dist);
    hari1000_spark_sprites.frame = t->frame;
    hari1000_packet = battle_draw_sprite_set(&hari1000_spark_sprites, D_801517C0->ot, 12, hari1000_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= D_801B4448)
        t->state = -1;
}

/* Sets the GTE to draw at pos, scaled and spun by spin; the normal it takes is never used. */
void hari1000_set_spun_gte(SVECTOR *pos, short scale, short spin)
{
    MATRIX r;
    MATRIX m = {0};
    VECTOR n;
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    VectorNormal((VECTOR *)m.t, &n);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    hari1000_flare_rot.vz = spin;
    RotMatrixYXZ(&hari1000_flare_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* A flare spinning and falling through its flipbook; nothing starts it. */
void hari1000_flare_task(void)
{
    Hari1000Task *t = (Hari1000Task *)&D_80162978[D_8015169C];

    hari1000_set_spun_gte(&t->pos, t->scale, t->spin);
    hari1000_flare_sprites.frame = t->target; /* this unused task's frame where the others keep the target */
    hari1000_packet = battle_draw_sprite_set(&hari1000_flare_sprites, D_801517C0->ot, 12, hari1000_packet);
    if (D_80062D98)
        return;
    t->spin += 0x80;
    t->to.vy += 0x20;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    if (++t->frame >= hari1000_flare_book.frames)
        t->state = -1;
}

/* A needle: flies by to till frame 8, then bounces off at random and falls tumbling, fading from 18, ends at 26. */
void hari1000_needle_task(void)
{
    MATRIX m, out;
    BattleDraw d = { hari1000_needle_model, 0, 0, 0x80, 0x20, 0 };
    Hari1000Task *t = (Hari1000Task *)&D_80162978[D_8015169C];
    SVECTOR rot;
    short a;
    short s;

    rot.vx = t->spin;
    rot.vy = t->heading;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &hari1000_needle_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    if (t->frame >= 18) {
        d.shade = (26 - t->frame) << 4;
        d.flags = 8;
    }
    hari1000_packet = battle_draw_part(&d, D_801517C0->ot, 12, hari1000_packet);
    if (D_80062D98)
        return;
    if (t->frame == 8) {
        a = rand() & 0xFFF;
        s = rand() % 16;
        t->to.vx = rcos(a) * s >> 8;
        t->to.vz = rsin(a) * s >> 8;
        hari1000_tipped_vector(-0x100, 50, &t->to);
        t->spin = rand() % 4096;
        t->heading = rand() % 4096;
    }
    if (t->frame >= 9) {
        t->spin += 0x80;
        t->to.vy += 0x20;
    }
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    if (++t->frame == 26)
        t->state = -1;
}

/* A target's clock, 40 frames: the cone of needles, the hit on 8 and the sparks on 9 to 11. */
void hari1000_main_task(void)
{
    Hari1000Task *t = (Hari1000Task *)&D_80162978[D_8015169C];
    Hari1000Task *p;
    SVECTOR rot, off, step;
    MATRIX m;
    long flag;
    short i;
    int a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        rot.vy = ratan2(t->to.vx - t->pos.vx, t->to.vz - t->pos.vz);
        rot.vz = 0;
        rot.vx = 0;
        RotMatrixYXZ(&rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        step.vx = (t->to.vx - t->pos.vx) / 8;
        step.vy = (t->to.vy - t->pos.vy) / 8;
        step.vz = (t->to.vz - t->pos.vz) / 8;
        for (i = 0; i < 30; i++) {
            p = (Hari1000Task *)&D_80162978[battle_task_start(hari1000_needle_task)];
            a = rand() & 0xFFF;
            off.vx = (unsigned)(rcos(a) * i / 30 * 5) >> 6;
            off.vy = (unsigned)(rsin(a) * i / 30 * 5) >> 6;
            off.vz = rand() % (rcos((i << 10) / 30) / 6);
            off.vz = (rand() & 1) ? off.vz : -off.vz;
            RotTransSV(&off, &off, &flag);
            p->pos.vx = t->pos.vx + off.vx;
            p->pos.vy = t->pos.vy + off.vy;
            p->pos.vz = t->pos.vz + off.vz;
            p->to.vx = step.vx;
            p->to.vy = step.vy;
            p->to.vz = step.vz;
            p->heading = rot.vy;
            p->spin = -0x400;
        }
    }
    if (t->frame == 8)
        battle_queue_target_hit(t->target);
    if (t->frame >= 9 && t->frame < 12) {
        p = (Hari1000Task *)&D_80162978[battle_task_start(hari1000_spark_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &p->pos);
        p->pos.vx += rand() % 1000 - 500;
        p->pos.vy += rand() % 1000 - 500;
        p->pos.vz += rand() % 1000 - 500;
        p->scale = 0x3000;
        p->dist = -D_801518E4[D_800FA6D4].size;
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A target: its clock from the attacker's hit bone to the target's. */
void hari1000_target(int target, int attacker)
{
    Hari1000Task *t = (Hari1000Task *)&D_80162978[battle_task_start(hari1000_main_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void hari1000_start(int targets, int attacker)
{
    battle_task_start(hari1000_flip_task);
    battle_queue_tim(hari1000_texture1, 0, 0, 0);
    battle_queue_tim(hari1000_texture0, 0, 0, 0);
    battle_queue_tim(hari1000_texture2, 0, 0, 0);
    battle_each_target(targets, attacker, 4, hari1000_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x63, attacker, 0x40);
}
