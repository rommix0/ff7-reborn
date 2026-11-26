/* MAGIC/M_BREAK.BIN: 0x801B0000-0x801B0AC4, then its sections, texture, models and sprites to 0x801B5980, and past the
 * file the packet buffers. HVSHOT's run, cut down: on each target at once a flash swells and spins at the attacker's
 * weapon for 22 frames, throwing sparks back along it for 14, sound 0x28 there; at frame 22 the screen fades, the hit
 * is queued and 20 sparks a frame for 3 frames burst from the target's hit bone, slowing as they fly. GCC 2.6.3,
 * ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* battle_scene.c's: an actor's weapon (0x40 bytes), a skeleton like the body's with one part. */
typedef struct {
    int anim_pos;
    void *parts[1];
    BattleNode bones[1];
    short x3C;
    unsigned char part_flags[1];
    unsigned char pad3F;
} BattleWeapon;
extern BattleWeapon D_800FA6D8[10];

/* Every task of the file sees its slot this way. A spark's state is also which frame of its set it shows. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
    SVECTOR vel;
    short scale;
} MBreakTask;

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rand(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char m_break_sections[]; /* the models' sections, handed back to BATTLE.X */
extern unsigned char m_break_texture[]; /* the texture */
extern MATRIX m_break_flash_matrix;          /* the flash's */
extern BattleDraw m_break_flash_draw;      /* the flash */
extern SVECTOR m_break_flash_rot, m_break_flash_rot2; /* the flash's two layers' turns */
extern VECTOR m_break_flash_stretch;          /* the outer layer's stretch */
extern BattleSpriteSet m_break_trail_sprites; /* the weapon's sparks */
extern BattleSpriteSet m_break_spark_sprites; /* the target's sparks */
extern unsigned char m_break_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *m_break_packet;       /* the next free packet */

void m_break_begin(int targets, int attacker);

void *m_break_start(int targets, int attacker)
{
    m_break_begin(targets, attacker);
    return m_break_sections;
}

/* The flash at the attacker's weapon: two layers spinning opposite ways, swelling, 22 frames; the screen fades in at
 * the last. */
void m_break_flash_task(void)
{
    MBreakTask *t = (MBreakTask *)&D_80162978[D_8015169C];
    VECTOR scale;
    MATRIX m;
    VECTOR spare1; /* spare1, spare2 unused: the game's frame has room for them */
    SVECTOR spare2;
    short frame = t->frame;

    if (frame < 22) {
        scale.vx = scale.vy = scale.vz = frame * 0x1C0 / 22 + 0x40;
        if (!D_80062D98) {
            m_break_flash_rot.vz += 0x280;
            m_break_flash_rot2.vz -= 0x1C0;
        }
        RotMatrixYXZ(&m_break_flash_rot, &m_break_flash_matrix);
        ScaleMatrix(&m_break_flash_matrix, &scale);
        CompMatrix(&D_800FA6D8[t->attacker].bones[0].m, &m_break_flash_matrix, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        m_break_flash_draw.flags = 0;
        m_break_packet = (POLY_FT4 *)battle_draw_part(&m_break_flash_draw, D_801517C0->ot, 12, (unsigned int *)m_break_packet);
        RotMatrixYXZ(&m_break_flash_rot2, &m_break_flash_matrix);
        ScaleMatrix(&m_break_flash_matrix, &scale);
        CompMatrix(&D_800FA6D8[t->attacker].bones[0].m, &m_break_flash_matrix, &m);
        ScaleMatrix(&m, &m_break_flash_stretch);
        SetRotMatrix(&m);
        m_break_flash_draw.flags = 8;
        m_break_packet = (POLY_FT4 *)battle_draw_part(&m_break_flash_draw, D_801517C0->ot - 4, 12, (unsigned int *)m_break_packet);
        if (frame == 21) {
            battle_fade_in(1);
            t->state = -1;
        }
    } else {
        t->state = -1;
    }
    if (!D_80062D98)
        t->frame++;
}

/* A spark thrown back along the weapon: brightening for 4 frames, 4 more at full. */
void m_break_trail_spark_task(void)
{
    MBreakTask *t = (MBreakTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 4) {
        m_break_trail_sprites.r = m_break_trail_sprites.g = m_break_trail_sprites.b = f << 5;
    } else if ((f -= 4) < 4) {
        m_break_trail_sprites.r = m_break_trail_sprites.g = m_break_trail_sprites.b = 0x80;
    } else {
        t->state = -1;
        goto end;
    }
    battle_place_scaled(&t->pos, t->scale, 0);
    m_break_trail_sprites.frame = t->state;
    m_break_packet = battle_draw_sprite_set(&m_break_trail_sprites, D_801517C0->ot, 12, m_break_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
end:;
}

/* A spark off the target: 5 frames, then fading for 10, slowing by a sixteenth a frame; ends when it reaches the
 * ground. */
void m_break_spark_task(void)
{
    MBreakTask *t = (MBreakTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5) {
        m_break_spark_sprites.r = m_break_spark_sprites.g = m_break_spark_sprites.b = 0x80;
    } else if ((f -= 5) < 10) {
        m_break_spark_sprites.r = m_break_spark_sprites.g = m_break_spark_sprites.b = -(f << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, t->scale, 0);
    m_break_spark_sprites.frame = t->state;
    m_break_packet = battle_draw_sprite_set(&m_break_spark_sprites, D_801517C0->ot, 12, m_break_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx = t->vel.vx * 15 >> 4;
    t->vel.vy = t->vel.vy * 15 >> 4;
    t->vel.vz = t->vel.vz * 15 >> 4;
    if (t->pos.vy > 0)
        t->state = -1;
}

/* A target's run, 51 frames: the flash and the sound at once, two sparks a frame along the weapon to 13; at 22 the
 * fade and the hit, and 20 sparks off the target a frame for 3 frames. */
void m_break_target_task(void)
{
    MBreakTask *t = (MBreakTask *)&D_80162978[D_8015169C];
    MBreakTask *n;
    SVECTOR rot, v;
    MATRIX m, w;
    VECTOR p;
    long flag;
    int i, f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 0) {
    } else if (f < 22) {
        if (!f) {
            n = (MBreakTask *)&D_80162978[battle_task_start(m_break_flash_task)];
            n->target = t->target;
            n->attacker = t->attacker;
            battle_sound(0x20, battle_pan_of(&D_801518E4[t->attacker].node.pos), 0x28);
        }
        if (f < 14) {
            battle_matrix_relative(&D_800FA63C.m, &D_800FA6D8[t->attacker].bones[0].m, &w);
            for (i = 0; i < 2; i++) {
                n = (MBreakTask *)&D_80162978[battle_task_start(m_break_trail_spark_task)];
                v.vx = v.vy = 0;
                v.vz = -(rand() % 1000 + 1000);
                rot.vx = (rand() & 0x3FF) - 0x200;
                rot.vy = (rand() & 0x3FF) - 0x200;
                rot.vz = 0;
                RotMatrixYXZ(&rot, &m);
                m.t[0] = m.t[1] = m.t[2] = -180;
                CompMatrix(&w, &m, &m);
                SetRotMatrix(&m);
                SetTransMatrix(&m);
                RotTrans(&v, &p, &flag);
                n->pos.vx = p.vx;
                n->pos.vy = p.vy;
                n->pos.vz = p.vz;
                n->vel.vx = (m.t[0] - p.vx) / 8;
                n->vel.vy = (m.t[1] - p.vy) / 8;
                n->vel.vz = (m.t[2] - p.vz) / 8;
                n->state = rand() % 3;
                n->scale = 0x1000;
            }
        }
    } else if ((f -= 22) < 7) {
        if (!f) {
            battle_fade_out(2);
            battle_queue_target_hit(t->target);
        }
        if (f < 3) {
            for (i = 0; i < 20; i++) {
                n = (MBreakTask *)&D_80162978[battle_task_start(m_break_spark_task)];
                battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
                v.vx = v.vy = 0;
                v.vz = -300 - rand() % 500;
                rot.vx = (rand() & 0x3FF) - 0x200;
                rot.vy = D_801518E4[t->attacker].node.rot.vy + (rand() & 0x3FF) - 0x200;
                rot.vz = 0;
                RotMatrixYXZ(&rot, &m);
                ApplyMatrixSV(&m, &v, &n->vel);
                n->scale = rand() % 2048 + 0x800;
                n->state = rand() % 3;
            }
        }
    } else if ((f -= 7) >= 15) {
        t->state = -1;
    }
    t->frame++;
}

void m_break_target(int target, int attacker)
{
    MBreakTask *t = (MBreakTask *)&D_80162978[battle_task_start(m_break_target_task)];

    t->target = target;
    t->attacker = attacker;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void m_break_flip_task(void)
{
    MBreakTask *t = (MBreakTask *)&D_80162978[D_8015169C];

    m_break_packet = (POLY_FT4 *)m_break_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void m_break_begin(int targets, int attacker)
{
    battle_queue_tim(m_break_texture, 0, 0, 0);
    battle_task_start(m_break_flip_task);
    battle_each_target(targets, attacker, 0, m_break_target);
}
