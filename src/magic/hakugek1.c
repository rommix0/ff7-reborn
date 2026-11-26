/* MAGIC/HAKUGEK1.BIN: 0x801B0000-0x801B12FC, then its texture, models, flipbooks and draw records, and the two packet
 * buffers. On each target (4 frames apart): two glows at the attacker's bones 11 and 12 (its fists?), turned toward
 * the target; on frame 20 two blasts land either side of the target, each a growing shell, five rising rings and 24
 * splashes thrown off the ground, with effect 0xFA at the target; the target is hit on 35. Effect 0x14 plays at the
 * attacker. GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task here: a target's (pos the attacker's hit bone, to the target's), a glow (to its turn), a splash
 * (moving by to, spun by spin, its frame cel), a ring (spun by spin, widened by scale). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;
    short spin;
    short cel;
    short scale;
    short pad1A;
    short target;
    short attacker;
} HakugekTask;

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char hakugek1_texture[]; /* the texture */
extern unsigned char hakugek1_shell_model0[], hakugek1_shell_model2[], hakugek1_shell_model1[], hakugek1_shell_model3[]; /* the shell's models */
extern int D_801D296C; /* the glow's frames (its flipbook hakugek1_glow_book +4) */
extern BattleSpriteSet hakugek1_glow_sprites; /* the glow */
extern BattleSpriteSet hakugek1_splash_sprites; /* a splash */
extern void *hakugek1_splash_books[3]; /* its flipbooks, 3 cels each */
extern BattleDraw hakugek1_ring_draw; /* a ring */
extern BattleDraw hakugek1_shell_draw; /* the shell */
extern short hakugek1_ring_widths[5]; /* the rings' widths */
extern unsigned char hakugek1_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *hakugek1_packet; /* the next free packet */

void hakugek1_begin(int targets, int attacker);

void hakugek1_start(int targets, int attacker)
{
    hakugek1_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void hakugek1_targets_middle(short mask, SVECTOR *out)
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
void hakugek1_tipped_vector(short base, short range, SVECTOR *out)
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
void hakugek1_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void hakugek1_flip_task(void)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[D_8015169C];

    hakugek1_packet = hakugek1_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A glow at the attacker's bone, turned by to, through its flipbook. */
void hakugek1_glow_task(void)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[i][0] = m.m[i][1] = m.m[i][2] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x3000;
    MulMatrix(&m, &D_800FA63C.m);
    RotMatrixYXZ(&t->to, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    hakugek1_glow_sprites.frame = t->frame;
    hakugek1_packet = battle_draw_sprite_set(&hakugek1_glow_sprites, D_801517C0->ot, 12, hakugek1_packet);
    if (D_80062D98)
        return;
    if (++t->frame == D_801D296C)
        t->state = -1;
}

/* A splash thrown off the ground, spinning and falling, fading from frame 12, 20 frames. */
void hakugek1_splash_task(void)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[D_8015169C];
    MATRIX r, m;
    SVECTOR rot;
    long flag;
    short i;
    short fade;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    fade = t->frame < 12 ? 8 : 20 - t->frame;
    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x2000;
    RotMatrixYXZ(&rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    hakugek1_splash_sprites.frame = t->cel % 3;
    hakugek1_splash_sprites.data = hakugek1_splash_books[t->cel / 3];
    hakugek1_splash_sprites.r = hakugek1_splash_sprites.g = hakugek1_splash_sprites.b = fade << 4;
    D_80163C74 = battle_draw_sprite_set(&hakugek1_splash_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    t->to.vy += 20;
    t->spin += 0x200;
    if (++t->frame == 20)
        t->state = -1;
}

/* A ring rising round the blast, widening, spinning and fading, 20 frames. */
void hakugek1_ring_task(void)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, out;
    VECTOR scale;

    rot.vz = 0;
    rot.vx = 0;
    rot.vy = t->spin;
    RotMatrixYXZ(&rot, &m);
    scale.vy = 0x1000;
    scale.vx = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    hakugek1_ring_draw.shade = t->frame * 200;
    hakugek1_packet = battle_draw_part(&hakugek1_ring_draw, D_801517C0->ot, 12, hakugek1_packet);
    if (D_80062D98)
        return;
    t->scale += 0x200;
    t->spin += 0x80;
    t->pos.vy += t->to.vy;
    if (++t->frame == 20)
        t->state = -1;
}

/* The blast's shell: four models growing on the ground at pos and fading, 20 frames. */
void hakugek1_shell_task(void)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, out;
    VECTOR scale;

    rot.vz = 0;
    rot.vx = 0;
    rot.vy = t->frame * 64;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 240 + 0x600;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    hakugek1_shell_draw.flags = 0x28;
    hakugek1_shell_draw.model = hakugek1_shell_model0;
    hakugek1_shell_draw.shade = 0x80 - t->frame * 6;
    hakugek1_packet = battle_draw_part(&hakugek1_shell_draw, D_801517C0->ot, 12, hakugek1_packet);
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 320 + 0x800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    hakugek1_shell_draw.flags = 0x28;
    hakugek1_shell_draw.model = hakugek1_shell_model1;
    hakugek1_shell_draw.shade = 0x80 - t->frame * 6;
    hakugek1_packet = battle_draw_part(&hakugek1_shell_draw, D_801517C0->ot, 12, hakugek1_packet);
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 240 + 0x600;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    hakugek1_shell_draw.flags = 0xA8;
    hakugek1_shell_draw.model = hakugek1_shell_model2;
    hakugek1_shell_draw.shade = t->frame * 48 + 0xC00;
    hakugek1_packet = battle_draw_part(&hakugek1_shell_draw, D_801517C0->ot, 12, hakugek1_packet);
    hakugek1_shell_draw.flags = 0xA8;
    hakugek1_shell_draw.model = hakugek1_shell_model3;
    hakugek1_shell_draw.shade = t->frame * 96;
    hakugek1_packet = battle_draw_part(&hakugek1_shell_draw, D_801517C0->ot, 12, hakugek1_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A target's clock, 45 frames: the glows, the two blasts on frame 20 and the hit on 35. */
void hakugek1_main_task(void)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[D_8015169C];
    HakugekTask *p;
    SVECTOR c;
    MATRIX unused;
    SVECTOR unused2;
    short i, j;
    short a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        a = ratan2(t->to.vx - t->pos.vx, t->to.vz - t->pos.vz);
        p = (HakugekTask *)&D_80162978[battle_task_start(hakugek1_glow_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[11], &p->pos);
        p->to.vx = 0;
        p->to.vy = a + 0x400;
        p->to.vz = -0x200;
        p = (HakugekTask *)&D_80162978[battle_task_start(hakugek1_glow_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[12], &p->pos);
        p->to.vx = 0;
        p->to.vy = a + 0x400;
        p->to.vz = -0x200;
    }
    if (t->frame == 20) {
        for (j = 0; j < 2; j++) {
            c.vx = t->to.vx + (rcos((j << 11) + 0x200) * 800 >> 12);
            c.vy = t->to.vy;
            c.vz = t->to.vz + (rsin((j << 11) + 0x200) * 800 >> 12);
            for (i = 0; i < 24; i++) {
                p = (HakugekTask *)&D_80162978[battle_task_start(hakugek1_splash_task)];
                p->pos.vx = c.vx + rand() % 400 - 200;
                p->pos.vz = c.vz + rand() % 400 - 200;
                p->pos.vy = 0;
                hakugek1_tipped_vector(-300, 50, &p->to);
                p->cel = rand() % 9;
            }
            p = (HakugekTask *)&D_80162978[battle_task_start(hakugek1_shell_task)];
            p->pos.vx = c.vx;
            p->pos.vy = 0;
            p->pos.vz = c.vz;
            for (i = 0; i < 5; i++) {
                p = (HakugekTask *)&D_80162978[battle_task_start(hakugek1_ring_task)];
                p->pos.vx = c.vx;
                p->pos.vy = c.vy;
                p->pos.vz = c.vz;
                p->pos.vy = (i - 4) * 80;
                p->scale = hakugek1_ring_widths[i];
                p->to.vy = (i - 4) * 10;
                p->spin = rand() % 4096;
            }
        }
        battle_play_effect_at_actor(0xFA, t->target, 0);
    }
    if (t->frame == 35)
        battle_queue_target_hit(t->target);
    if (++t->frame == 45)
        t->state = -1;
}

/* A target: its clock from the attacker's hit bone to the target's. */
void hakugek1_target(int target, int attacker)
{
    HakugekTask *t = (HakugekTask *)&D_80162978[battle_task_start(hakugek1_main_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    t->attacker = attacker;
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x14, attacker, 0);
}

void hakugek1_begin(int targets, int attacker)
{
    battle_task_start(hakugek1_flip_task);
    battle_queue_tim(hakugek1_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, hakugek1_target);
}
