/* MAGIC/MIZUFUKI.BIN: 0x801B0000-0x801B149C, then its texture, sprites and model. From the attacker's bone 8 a
 * stream of drops (8 a frame over 5 frames, a flash at the mouth) flies to each target, 4 frames apart, where the
 * first drop bursts into a splash and 10 droplets; then splashes circle the target over frames 10-18 and at frame 15 a
 * spout rises under it, throwing sparks, rings and mist, sound 0x1BE at the target; the hit at frame 55. The fog goes
 * black over the effect. GCC 2.6.3, ASPSX 2.21 with --expand-div (its divide by a variable checks), -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char rgbc[4];
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */
extern short D_801590D4; /* the battle task running */

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);

/* A target's task: from the attacker's bone 8, vel a frame toward the target; 70 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short pad14[4];
    short target;
} MizufukiShot;

/* A sprite at pos, moving by vel. A ring turns by angle at radius; a splash or a ring plays the sprite file kind; a
 * drop of the stream is index of its frame's 8, kind its size step. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle, radius, side, kind, index;
} MizufukiSprite;

extern unsigned char mizufuki_texture[]; /* the texture */
extern int mizufuki_flash_frames; /* the flash's frame count, in its sprite file */
extern int mizufuki_spark_frames; /* a spark's frame count, in its sprite file */
extern BattleSpriteSet mizufuki_splash; /* the splash */
extern unsigned char *mizufuki_splash_files[2]; /* the splashes' sprite files: the frame count at +4 */
extern BattleSpriteSet mizufuki_flash; /* the flash */
extern BattleSpriteSet mizufuki_spark; /* a spark */
extern BattleSpriteSet mizufuki_ring; /* a ring */
extern unsigned char *mizufuki_ring_files[2]; /* the rings' sprite files */
extern BattleSpriteSet mizufuki_mist; /* the mist */
extern VECTOR mizufuki_spout_scale; /* the spout's scale */
extern BattleDraw mizufuki_spout_draw; /* the spout */
extern short mizufuki_spout_shade; /* the spout's shade, /8 */
extern BattleSpriteSet mizufuki_drop; /* a drop of the stream */
extern unsigned char mizufuki_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *mizufuki_packet; /* the next free packet */
extern short mizufuki_flight_frames; /* the frames the stream takes to reach the last target */
extern short mizufuki_last_target; /* the last target */

void mizufuki_begin(int targets, int attacker);

void mizufuki_start(int targets, int attacker)
{
    mizufuki_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void mizufuki_flip_task(void)
{
    MizufukiShot *t = (MizufukiShot *)&D_80162978[D_8015169C];

    mizufuki_packet = mizufuki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void mizufuki_splash_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    mizufuki_splash.frame = t->frame;
    mizufuki_splash.data = mizufuki_splash_files[t->kind];
    mizufuki_packet = battle_draw_sprite_set(&mizufuki_splash, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)mizufuki_splash_files[t->kind])[1])
        t->state = -1;
}

void mizufuki_flash_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    mizufuki_flash.frame = t->frame;
    mizufuki_packet = battle_draw_sprite_set(&mizufuki_flash, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    if (++t->frame == mizufuki_flash_frames)
        t->state = -1;
}

/* A droplet, a battle task: it draws into BATTLE.X's packets. */
void mizufuki_droplet_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_801621F0[D_801590D4];
    TILE_1 *tile;
    long z, p, flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    tile = D_80163C74;
    SetTile1(tile);
    z = RotTransPers(&t->pos, (long *)&tile->x0, &p, &flag);
    if (z > 0) {
        tile->r0 = tile->g0 = tile->b0 = 0x80;
        AddPrim(&D_801517C0->ot[z >> 2], tile);
        D_80163C74 = tile + 1;
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx -= t->vel.vx / 4;
    t->vel.vy -= t->vel.vy / 4;
    t->vel.vz -= t->vel.vz / 4;
    if (++t->frame == 10)
        t->state = -1;
}

void mizufuki_spark_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    mizufuki_spark.frame = t->frame;
    mizufuki_packet = battle_draw_sprite_set(&mizufuki_spark, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == mizufuki_spark_frames)
        t->state = -1;
}

void mizufuki_ring_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_80162978[D_8015169C];
    SVECTOR v;

    v.vx = t->pos.vx + (rsin(t->angle) * t->radius >> 12);
    v.vz = t->pos.vz + (rcos(t->angle) * t->radius >> 12);
    v.vy = t->pos.vy;
    battle_place_scaled(&v, 0x1000, 0);
    mizufuki_ring.data = mizufuki_ring_files[t->kind];
    mizufuki_packet = battle_draw_sprite_set(&mizufuki_ring, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 200;
    t->angle += 0x100;
    t->radius += 100;
    if (++t->frame == 16)
        t->state = -1;
}

void mizufuki_mist_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_80162978[D_8015169C];
    short grey;
    short f;

    f = t->frame;
    grey = 8;
    if (t->frame >= 12)
        grey = 20 - f;
    battle_place_scaled(&t->pos, 0x800, 0);
    mizufuki_mist.rgbc[0] = mizufuki_mist.rgbc[1] = mizufuki_mist.rgbc[2] = grey << 4;
    mizufuki_packet = battle_draw_sprite_set(&mizufuki_mist, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 10;
    if (++t->frame == 20)
        t->state = -1;
}

/* The spout: turning, its shade up for 16 frames and down from 30; for 37 frames it throws two sparks, a ring and
 * two puffs of mist a frame. */
void mizufuki_spout_task(void)
{
    MizufukiShot *t = (MizufukiShot *)&D_80162978[D_8015169C];
    MizufukiSprite *n;
    SVECTOR rot;
    MATRIX cm, m;
    short i, a;

    rot.vx = rot.vz = 0;
    rot.vy = t->frame << 6;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &mizufuki_spout_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + 400;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    mizufuki_spout_draw.shade = mizufuki_spout_shade << 3;
    mizufuki_packet = battle_draw_part(&mizufuki_spout_draw, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    if (t->frame < 37) {
        for (i = 0; i < 2; i++) {
            n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_spark_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n->vel.vx = rsin(t->frame * 192 + i * 0x800) * 70 >> 12;
            n->vel.vz = rcos(t->frame * 192 + i * 0x800) * 70 >> 12;
            n->vel.vy = -180;
        }
        n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_ring_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->angle = rand() % 4096;
        n->radius = 0;
        n->kind = rand() % 2;
        for (i = 0; i < 2; i++) {
            n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_mist_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            a = rand() % 4096;
            n->vel.vx = rsin(a) * 120 >> 12;
            n->vel.vz = rcos(a) * 120 >> 12;
            n->vel.vy = -100 - rand() % 100;
        }
    }
    if (t->frame < 16)
        mizufuki_spout_shade++;
    if (t->frame >= 30)
        mizufuki_spout_shade--;
    if (++t->frame == 45)
        t->state = -1;
}

/* A drop of the stream, growing smaller toward its tail; the first of the first frame's 8 bursts at the target as it
 * arrives. */
void mizufuki_drop_task(void)
{
    MizufukiSprite *t = (MizufukiSprite *)&D_80162978[D_8015169C];
    MizufukiSprite *n;
    SVECTOR rot, v;
    MATRIX m;
    short i;

    battle_place_scaled(&t->pos, (short)(t->kind * 200 + 0x1000), 0);
    mizufuki_packet = battle_draw_sprite_set(&mizufuki_drop, D_801517C0->ot, 12, mizufuki_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->angle += 0x80;
    if (t->frame == mizufuki_flight_frames) {
        if (!t->index) {
            n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_splash_task)];
            battle_bone_position(mizufuki_last_target, D_801518E4[mizufuki_last_target].bone[0], &n->pos);
            n->pos.vx += rand() % 800 - 400;
            n->pos.vy += rand() % 800 - 400;
            n->pos.vz += rand() % 800 - 400;
            n->kind = 0;
            for (i = 0; i < 10; i++) {
                n = (MizufukiSprite *)&D_801621F0[battle_task60_start(mizufuki_droplet_task)];
                battle_bone_position(mizufuki_last_target, D_801518E4[mizufuki_last_target].bone[0], &n->pos);
                v.vy = v.vx = 0;
                v.vz = rand() % 100 + 250;
                rot.vx = rand();
                rot.vy = rand();
                rot.vz = 0;
                RotMatrix(&rot, &m);
                ApplyMatrixSV(&m, &v, &n->vel);
            }
        }
        t->state = -1;
    }
    if (++t->frame == 20)
        t->state = -1;
}

void mizufuki_target_task(void)
{
    MizufukiShot *t = (MizufukiShot *)&D_80162978[D_8015169C];
    MizufukiSprite *n;
    VECTOR unused; /* the game's frame has 16 bytes of locals nothing uses */
    short i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_flash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->frame < 5) {
        for (i = 0; i < 8; i++) {
            n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_drop_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n->pos.vx += t->vel.vx * (7 - i) / 8;
            n->pos.vy += t->vel.vy * (7 - i) / 8;
            n->pos.vz += t->vel.vz * (7 - i) / 8;
            n->vel.vx = t->vel.vx;
            n->vel.vy = t->vel.vy;
            n->vel.vz = t->vel.vz;
            n->kind = (5 - t->frame) * 8 - i;
            n->angle = rand() % 4096;
            n->side = rand() % 2;
            n->radius = n->kind * 20 + rand() % 200;
            n->index = i;
        }
    }
    if (t->frame == 55)
        battle_queue_target_hit(t->target);
    if (t->frame >= 10 && t->frame <= 18) {
        a = t->frame * 512 - 0x1800;
        n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vx += rcos(a) * 600 >> 12;
        n->pos.vy += rsin(a) * 600 >> 12;
        n->kind = 1;
    }
    if (t->frame == 15) {
        n = (MizufukiSprite *)&D_80162978[battle_task_start(mizufuki_spout_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vy = 0;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x1BE, t->target, 0);
    }
    if (++t->frame == 70) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void mizufuki_target(int target, int attacker)
{
    MizufukiShot *t = (MizufukiShot *)&D_80162978[battle_task_start(mizufuki_target_task)];
    VECTOR n, d;
    SVECTOR to;

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &to);
    d.vx = to.vx - t->pos.vx;
    d.vy = to.vy - t->pos.vy;
    d.vz = to.vz - t->pos.vz;
    VectorNormal(&d, &n);
    t->vel.vx = n.vx * 1000 >> 12;
    t->vel.vy = n.vy * 1000 >> 12;
    t->vel.vz = n.vz * 1000 >> 12;
    mizufuki_flight_frames = t->vel.vz ? d.vz / t->vel.vz : 1;
    t->target = mizufuki_last_target = target;
}

void mizufuki_begin(int targets, int attacker)
{
    battle_task_start(mizufuki_flip_task);
    battle_queue_tim(mizufuki_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, mizufuki_target);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0xC00, 10);
}
