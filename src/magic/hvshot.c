/* MAGIC/HVSHOT.BIN: 0x801B0000-0x801B10AC, then its sections, texture, models and sprites to 0x801B5398, and past the
 * file the shards' turns and the packet buffers. Each target at once: a flash swells and spins at the attacker's
 * weapon for 22 frames, throwing sparks back along it for 14, sound 0x28 there; at frame 22 the screen fades, the hit
 * is queued and 50 shards and 30 sparks burst from the target's hit bone, the shards tumbling and falling. GCC 2.6.3,
 * ASPSX 2.21, -G0. */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its corner, size and colour as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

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

/* Every task of the file sees its slot this way. A spark's or shard's state is also which of 3 sprites it shows. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
    SVECTOR vel;
    short scale;
} HvshotTask;

/* A shard's turn and its spin a frame, kept by its task's slot. */
typedef struct {
    SVECTOR rot, spin;
} HvshotTumble;

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char hvshot_sections[]; /* the models' sections, handed back to BATTLE.X */
extern unsigned char hvshot_texture[]; /* the texture */
extern MATRIX hvshot_flash_matrix; /* the flash's */
extern BattleDraw hvshot_flash_draw; /* the flash */
extern SVECTOR hvshot_flash_rot, hvshot_flash_rot2; /* the flash's two layers' turns */
extern VECTOR hvshot_flash_stretch; /* the outer layer's stretch */
extern BattleSprite hvshot_trail_sprites[3]; /* the weapon's sparks */
extern BattleSprite hvshot_shard_sprites[3]; /* the shards */
extern BattleSprite hvshot_spark_sprites[3]; /* the target's sparks */
extern HvshotTumble hvshot_tumbles[100]; /* past the file */
extern unsigned char hvshot_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *hvshot_packet; /* the next free packet */

void hvshot_begin(int targets, int attacker);
void hvshot_trail_spark_task(void);

void *hvshot_start(int targets, int attacker)
{
    hvshot_begin(targets, attacker);
    return hvshot_sections;
}

/* The flash at the attacker's weapon: two layers spinning opposite ways, swelling, 22 frames; the screen fades in at
 * the last. */
void hvshot_flash_task(void)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[D_8015169C];
    VECTOR scale;
    MATRIX m;
    VECTOR spare1; /* spare1, spare2 unused: the game's frame has room for them */
    SVECTOR spare2;
    short frame = t->frame;

    if (frame < 22) {
        scale.vx = scale.vy = scale.vz = frame * 0xE00 / 22 + 0x200;
        if (!D_80062D98) {
            hvshot_flash_rot.vz += 0x280;
            hvshot_flash_rot2.vz -= 0x1C0;
        }
        RotMatrixYXZ(&hvshot_flash_rot, &hvshot_flash_matrix);
        ScaleMatrix(&hvshot_flash_matrix, &scale);
        CompMatrix(&D_800FA6D8[t->attacker].bones[0].m, &hvshot_flash_matrix, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        hvshot_flash_draw.flags = 0;
        hvshot_packet = (POLY_FT4 *)battle_draw_part(&hvshot_flash_draw, D_801517C0->ot, 12, (unsigned int *)hvshot_packet);
        RotMatrixYXZ(&hvshot_flash_rot2, &hvshot_flash_matrix);
        ScaleMatrix(&hvshot_flash_matrix, &scale);
        CompMatrix(&D_800FA6D8[t->attacker].bones[0].m, &hvshot_flash_matrix, &m);
        ScaleMatrix(&m, &hvshot_flash_stretch);
        SetRotMatrix(&m);
        hvshot_flash_draw.flags = 8;
        hvshot_packet = (POLY_FT4 *)battle_draw_part(&hvshot_flash_draw, D_801517C0->ot, 12, (unsigned int *)hvshot_packet);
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

/* Block order: the game keeps the ending branch after the full-grey one, this C's jumps put it first (if/else,
 * goto and nested forms tried). */
#ifdef NON_MATCHING
/* A spark thrown back along the weapon: brightening for 4 frames, 4 more at full. */
void hvshot_trail_spark_task(void)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 4) {
        hvshot_trail_sprites[t->state].r = hvshot_trail_sprites[t->state].g = hvshot_trail_sprites[t->state].b = f << 5;
    } else if ((f -= 4) < 4) {
        hvshot_trail_sprites[t->state].r = hvshot_trail_sprites[t->state].g = hvshot_trail_sprites[t->state].b = 0x80;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, t->scale, 0);
    hvshot_packet = battle_draw_sprite(&hvshot_trail_sprites[t->state], D_801517C0->ot, 12, hvshot_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}
#else
INCLUDE_ASM("asm/magic/hvshot/nonmatchings/hvshot", hvshot_trail_spark_task);
#endif

/* A shard off the target: tumbling and falling, 14 frames, then fading for 8; ends when it reaches the ground. */
void hvshot_shard_task(void)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    long flag;
    int f = t->frame;

    if (f < 14) {
        hvshot_shard_sprites[t->state].r = hvshot_shard_sprites[t->state].g = hvshot_shard_sprites[t->state].b = 0x80;
        hvshot_shard_sprites[t->state].code = 0x2C;
    } else if ((f -= 14) < 8) {
        hvshot_shard_sprites[t->state].r = hvshot_shard_sprites[t->state].g = hvshot_shard_sprites[t->state].b = -(f << 7) / 8 + 0x80;
        hvshot_shard_sprites[t->state].code = 0x2E;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&hvshot_tumbles[D_8015169C].rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    hvshot_packet = battle_draw_sprite(&hvshot_shard_sprites[t->state], D_801517C0->ot, 12, hvshot_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 10;
    hvshot_tumbles[D_8015169C].rot.vx += hvshot_tumbles[D_8015169C].spin.vx;
    hvshot_tumbles[D_8015169C].rot.vy += hvshot_tumbles[D_8015169C].spin.vy;
    hvshot_tumbles[D_8015169C].rot.vz += hvshot_tumbles[D_8015169C].spin.vz;
    if (t->pos.vy > 0)
        t->state = -1;
}

/* A spark off the target: 14 frames, then fading for 8; ends when it reaches the ground. */
void hvshot_spark_task(void)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 14) {
        hvshot_spark_sprites[t->state].r = hvshot_spark_sprites[t->state].g = hvshot_spark_sprites[t->state].b = 0x80;
    } else if ((f -= 14) < 8) {
        hvshot_spark_sprites[t->state].r = hvshot_spark_sprites[t->state].g = hvshot_spark_sprites[t->state].b = -(f << 7) / 8 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, t->scale, 0);
    hvshot_packet = battle_draw_sprite(&hvshot_spark_sprites[t->state], D_801517C0->ot, 12, hvshot_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0)
        t->state = -1;
}

/* A target's run, 51 frames: the flash and the sound at once, two sparks a frame along the weapon to 13; at 22 the
 * fade, the hit, the shards and the sparks off the target. */
void hvshot_target_task(void)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[D_8015169C];
    HvshotTask *n;
    SVECTOR rot, v;
    MATRIX m, w;
    VECTOR p;
    long flag;
    int i, slot, f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 0) {
    } else if (f < 22) {
        if (!f) {
            n = (HvshotTask *)&D_80162978[battle_task_start(hvshot_flash_task)];
            n->target = t->target;
            n->attacker = t->attacker;
            battle_sound(0x20, battle_pan_of(&D_801518E4[t->attacker].node.pos), 0x28);
        }
        if (f < 14) {
            battle_matrix_relative(&D_800FA63C.m, &D_800FA6D8[t->attacker].bones[0].m, &w);
            for (i = 0; i < 2; i++) {
                n = (HvshotTask *)&D_80162978[battle_task_start(hvshot_trail_spark_task)];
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
            for (i = 0; i < 50; i++) {
                slot = battle_task_start(hvshot_shard_task);
                n = (HvshotTask *)&D_80162978[slot];
                battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
                v.vx = v.vy = 0;
                v.vz = -100 - rand() % 200;
                rot.vx = (rand() & 0x7FF) - 0x400;
                rot.vy = D_801518E4[t->attacker].node.rot.vy + (rand() & 0x7FF) + 0x400;
                rot.vz = 0;
                RotMatrixYXZ(&rot, &m);
                ApplyMatrixSV(&m, &v, &n->vel);
                n->scale = rand() % 6144 + 0x800;
                n->state = rand() % 3;
                hvshot_tumbles[slot].rot.vx = rand() & 0xFFF;
                hvshot_tumbles[slot].rot.vy = rand() & 0xFFF;
                hvshot_tumbles[slot].rot.vz = rand() & 0xFFF;
                hvshot_tumbles[slot].spin.vx = rand() % 150 + 50;
                hvshot_tumbles[slot].spin.vy = rand() % 150 + 50;
                hvshot_tumbles[slot].spin.vz = rand() % 150 + 50;
            }
            for (i = 0; i < 30; i++) {
                n = (HvshotTask *)&D_80162978[battle_task_start(hvshot_spark_task)];
                battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
                v.vx = v.vy = 0;
                v.vz = -500 - rand() % 300;
                rot.vx = (rand() & 0x7FF) - 0x400;
                rot.vy = D_801518E4[t->attacker].node.rot.vy + (rand() & 0x7FF) + 0x400;
                rot.vz = 0;
                RotMatrixYXZ(&rot, &m);
                ApplyMatrixSV(&m, &v, &n->vel);
                n->scale = rand() % 6144 + 0x800;
                n->state = rand() % 3;
            }
        }
    } else if ((f -= 7) >= 15) {
        t->state = -1;
    }
    t->frame++;
}

void hvshot_target(int target, int attacker)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[battle_task_start(hvshot_target_task)];

    t->target = target;
    t->attacker = attacker;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hvshot_flip_task(void)
{
    HvshotTask *t = (HvshotTask *)&D_80162978[D_8015169C];

    hvshot_packet = (POLY_FT4 *)hvshot_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void hvshot_begin(int targets, int attacker)
{
    battle_queue_tim(hvshot_texture, 0, 0, 0);
    battle_task_start(hvshot_flip_task);
    battle_each_target(targets, attacker, 0, hvshot_target);
}
