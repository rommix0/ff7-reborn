/* MAGIC/FREEZE.BIN, Freeze: 0x801B0000-0x801B1840, then its texture, models, sprites, the two packet buffers and the
 * target. On each target: the fog turns blue, from frame 4 shards fly in from a ring round it (sounds 0x1C4 and
 * 0x1C5), at frame 34 an ice block forms with a flash, a column of rings rises from 44, snow bursts from 39 and
 * rises from 79, when the target is hit; the fog clears at 94. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the grey as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char rgbc[4];
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;


/* A task: the shards (state holds how many frames late it started), the models, the snow (moving by d a frame);
 * scale grows by grow, grow eases by 149/256. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    short scale, grow;
} FreezeTask;

/* The scratchpad. */
typedef struct {
    MATRIX m;
    SVECTOR rot;
    VECTOR out;
    long flag;
} FreezeScratch;
#define SCRATCH ((FreezeScratch *)0x1F800000)

int rsin(int a);
int rcos(int a);
int rand(void);
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void ReadGeomOffset(long *x, long *y);
long ReadGeomScreen(void);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
int battle_pan_of(SVECTOR *v);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */

extern unsigned char freeze_tim[]; /* the texture (a TIM) */
extern unsigned char freeze_flake_frames[]; /* the snow's frame count, in its sprite file */
extern BattleSpriteSet freeze_shard; /* a shard */
extern BattleDraw freeze_block_draw; /* the ice block */
extern MATRIX freeze_block_matrix;
extern BattleDraw freeze_flash_draw; /* the flash, on the screen */
extern MATRIX freeze_flash_matrix;
extern BattleDraw freeze_glow_draw; /* the block's glow */
extern MATRIX freeze_glow_matrix;
extern BattleDraw freeze_column_draw; /* the column */
extern MATRIX freeze_column_matrix;
extern BattleDraw freeze_ring_draw; /* a ring of the column */
extern MATRIX freeze_ring_matrix;
extern BattleSpriteSet freeze_flake; /* a snowflake */
extern unsigned char freeze_packets[2][0x8000]; /* the packets of this frame and the last */
extern POLY_FT4 *freeze_packet; /* the next free packet */
extern int freeze_target_actor; /* the target */
extern SVECTOR freeze_target_pos; /* its hit bone */

void freeze_begin(int targets, int arg);

void freeze_start(int targets, int arg)
{
    freeze_begin(targets, arg);
}

/* A shard: fades in, bobs for 25 frames less how late it started, then flies into the target over 5. */
void freeze_shard_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    int grey, k;

    if (t->frame < 5)
        grey = (t->frame << 7) / 5;
    else
        grey = 0x80;
    freeze_shard.rgbc[0] = freeze_shard.rgbc[1] = freeze_shard.rgbc[2] = grey;
    k = t->frame + t->state;
    if (k < 25) {
        if (!D_80062D98)
            t->pos.vy += rsin((t->frame << 12) / 40) * 70 >> 12;
    } else if ((k -= 25) < 5) {
        if (!k) {
            t->dx = (freeze_target_pos.vx - t->pos.vx) / 5;
            t->dy = (freeze_target_pos.vy - t->pos.vy) / 5;
            t->dz = (freeze_target_pos.vz - t->pos.vz) / 5;
        }
        if (!D_80062D98) {
            t->pos.vx += t->dx;
            t->pos.vy += t->dy;
            t->pos.vz += t->dz;
        }
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, t->scale, 0);
    freeze_packet = battle_draw_sprite_set(&freeze_shard, D_801517C0->ot, 12, freeze_packet);
    if (!D_80062D98)
        t->frame++;
}

/* For 20 frames three shards a frame, each on a random point 2000 to 5000 out from the target. */
void freeze_shards_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    FreezeTask *n;
    int i, dist;
    MATRIX *m;
    SVECTOR *rot;
    VECTOR *out;
    long *flag;

    if (D_80062D98)
        return;
    m = &SCRATCH->m;
    rot = &SCRATCH->rot;
    out = &SCRATCH->out;
    flag = &SCRATCH->flag;
    for (i = 0; i < 3; i++) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_shard_task)];
        n->state = t->frame;
        dist = rand() % 3000 + 2000;
        rot->vx = 0;
        rot->vy = rand() & 0xFFF;
        rot->vz = 0x100 - rand() % 2560;
        RotMatrixYXZ(rot, m);
        m->t[0] = freeze_target_pos.vx;
        m->t[1] = freeze_target_pos.vy;
        m->t[2] = freeze_target_pos.vz;
        SetRotMatrix(m);
        SetTransMatrix(m);
        rot->vx = dist;
        rot->vy = 0;
        rot->vz = 0;
        RotTrans(rot, out, flag);
        n->pos.vx = out->vx;
        n->pos.vy = out->vy;
        n->pos.vz = out->vz;
        n->scale = rand() % 3328 + 0x500;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* The ice block: fades in over 5 frames, holds 40, fades out over 15. */
void freeze_block_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    MATRIX *m = &SCRATCH->m;

    if (f < 5) {
        freeze_block_draw.flags = 0x88;
        freeze_block_draw.shade = -(f << 12) / 5 + 0x1000;
    } else if ((f -= 5) < 40) {
        freeze_block_draw.flags = 0x80;
        freeze_block_draw.shade = 0;
    } else if ((f -= 40) < 15) {
        freeze_block_draw.flags = 0x88;
        freeze_block_draw.shade = (f << 12) / 15;
    } else {
        t->state = -1;
        return;
    }
    freeze_block_matrix.t[0] = t->pos.vx;
    freeze_block_matrix.t[1] = t->pos.vy;
    freeze_block_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &freeze_block_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    freeze_packet = (POLY_FT4 *)battle_draw_part(&freeze_block_draw, D_801517C0->ot, 12, (unsigned int *)freeze_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The flash: grows over 4 frames, then fades over 4, drawn flat on the screen in front of everything. */
void freeze_flash_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    DVECTOR sxy;
    long p, flag, ofx, ofy;
    int f = t->frame;
    int scale;

    if (f < 4) {
        freeze_flash_draw.shade = 0;
        scale = f * 0x440 + 0x400;
    } else if ((f -= 4) < 4) {
        freeze_flash_draw.shade = f << 10;
        scale = 0x1500;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(&t->pos, (long *)&sxy, &p, &flag);
    ReadGeomOffset(&ofx, &ofy);
    freeze_flash_matrix.t[0] = (sxy.vx - ofx) << 5;
    freeze_flash_matrix.t[1] = (sxy.vy - ofy) << 5;
    freeze_flash_matrix.t[2] = ReadGeomScreen() << 5;
    freeze_flash_matrix.m[0][0] = freeze_flash_matrix.m[1][1] = freeze_flash_matrix.m[2][2] = scale;
    SetRotMatrix(&freeze_flash_matrix);
    SetTransMatrix(&freeze_flash_matrix);
    SetFarColor(0, 0, 0);
    freeze_packet = (POLY_FT4 *)battle_draw_part(&freeze_flash_draw, D_801517C0->tail + 5, 0, (unsigned int *)freeze_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The glow: holds 10 frames, fades over 5, growing. */
void freeze_glow_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    MATRIX *m = &SCRATCH->m;

    if (f < 10) {
        freeze_glow_draw.shade = 0;
    } else if ((f -= 10) < 5) {
        freeze_glow_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    freeze_glow_matrix.m[0][0] = freeze_glow_matrix.m[2][2] = t->frame * 256 + 256;
    freeze_glow_matrix.m[1][1] = (t->frame * 7 << 8) / 15 + 0x100;
    freeze_glow_matrix.t[0] = t->pos.vx;
    freeze_glow_matrix.t[1] = t->pos.vy;
    freeze_glow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &freeze_glow_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    freeze_packet = (POLY_FT4 *)battle_draw_part(&freeze_glow_draw, D_801517C0->ot, 12, (unsigned int *)freeze_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A glow every 5 frames for 5 frames: one. */
void freeze_glows_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    FreezeTask *n;

    if (D_80062D98)
        return;
    if (!(t->frame % 5)) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_glow_task)];
        n->pos.vx = freeze_target_pos.vx;
        n->pos.vy = 0;
        n->pos.vz = freeze_target_pos.vz;
    }
    if (++t->frame >= 5)
        t->state = -1;
}

/* The column: grows over 5 frames, holds 30, fades over 15. */
void freeze_column_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    MATRIX *m = &SCRATCH->m;

    if (f < 5) {
        freeze_column_draw.flags = 0x80;
        freeze_column_draw.shade = 0;
        freeze_column_matrix.m[0][0] = freeze_column_matrix.m[1][1] = freeze_column_matrix.m[2][2] = t->frame * 144 + 0x80;
    } else if ((f -= 5) < 30) {
        freeze_column_draw.flags = 0x80;
        freeze_column_draw.shade = 0;
        freeze_column_matrix.m[0][0] = freeze_column_matrix.m[1][1] = freeze_column_matrix.m[2][2] = 0x350;
    } else if ((f -= 30) < 15) {
        freeze_column_draw.flags = 0x88;
        freeze_column_matrix.m[0][0] = freeze_column_matrix.m[1][1] = freeze_column_matrix.m[2][2] = 0x350;
        freeze_column_draw.shade = (f << 12) / 15;
    } else {
        t->state = -1;
        return;
    }
    freeze_column_matrix.t[0] = t->pos.vx;
    freeze_column_matrix.t[1] = t->pos.vy;
    freeze_column_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &freeze_column_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    freeze_packet = (POLY_FT4 *)battle_draw_part(&freeze_column_draw, D_801517C0->ot, 12, (unsigned int *)freeze_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A ring of the column: holds 3 frames, fades over 10, widening as it rises. */
void freeze_ring_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    MATRIX *m = &SCRATCH->m;

    if (f < 3) {
        freeze_ring_draw.shade = 0;
    } else if ((f -= 3) < 10) {
        freeze_ring_draw.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    freeze_ring_matrix.m[0][0] = freeze_ring_matrix.m[2][2] = t->scale;
    freeze_ring_matrix.t[0] = t->pos.vx;
    freeze_ring_matrix.t[1] = t->pos.vy;
    freeze_ring_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &freeze_ring_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    freeze_packet = (POLY_FT4 *)battle_draw_part(&freeze_ring_draw, D_801517C0->ot, 12, (unsigned int *)freeze_packet);
    if (!D_80062D98) {
        t->scale += t->grow;
        t->grow = t->grow * 149 >> 8;
        t->frame++;
    }
}

/* A ring every 3 frames for 9, at random heights. */
void freeze_rings_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    FreezeTask *n;

    if (D_80062D98)
        return;
    if (!(t->frame % 3)) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_ring_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = -(rand() % 2180 + 0x140);
        n->pos.vz = t->pos.vz;
        n->scale = rand() % 768 + 0x400;
        n->grow = rand() % 256 + 0x300;
    }
    if (++t->frame >= 9)
        t->state = -1;
}

/* A snowflake: its sprite's frames, drifting by d. */
void freeze_flake_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    freeze_flake.frame = t->frame;
    freeze_packet = battle_draw_sprite_set(&freeze_flake, D_801517C0->ot, 12, freeze_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    if (t->frame >= freeze_flake_frames[0])
        t->state = -1;
}

/* For 40 frames six flakes a frame round the target: three rising from up in the air, three spreading on the
 * ground. */
void freeze_snow_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    FreezeTask *n;
    int i, angle, dist;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_flake_task)];
        angle = rand() & 0xFFF;
        dist = rand() % 500 + 1000;
        n->pos.vx = t->pos.vx + (rsin(angle) * dist >> 12);
        n->pos.vy = -(rand() % 2500 + 500);
        n->pos.vz = t->pos.vz + (rcos(angle) * dist >> 12);
        n->dx = 0;
        n->dy = 50;
        n->dz = 0;
        n->scale = rand() % 10240 + 0x1000;
    }
    for (i = 0; i < 3; i++) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_flake_task)];
        angle = rand() & 0xFFF;
        dist = rand() % 500 + 1000;
        n->pos.vx = t->pos.vx + (rsin(angle) * dist >> 12);
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz + (rcos(angle) * dist >> 12);
        n->dx = (unsigned)(rsin(angle) * 65) >> 11;
        n->dy = 0;
        n->dz = (unsigned)(rcos(angle) * 65) >> 11;
        n->scale = rand() % 10240 + 0x1000;
    }
    if (++t->frame >= 40)
        t->state = -1;
}

/* A target's task: 95 frames. */
void freeze_target_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];
    FreezeTask *n;

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_ease_start(0x400, 4);
        D_800F5B70 = 0;
        D_800F5B71 = 0;
        D_800F5B72 = 0x80;
    }
    if (t->frame == 4) {
        battle_sound(0x21, battle_pan_of(&freeze_target_pos), 0x1C4, 0x1C5);
        battle_task_start(freeze_shards_task);
    }
    if (t->frame == 34) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_block_task)];
        n->pos.vx = freeze_target_pos.vx;
        n->pos.vy = -1400;
        n->pos.vz = freeze_target_pos.vz;
    }
    if (t->frame == 34) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_flash_task)];
        n->pos.vx = freeze_target_pos.vx;
        n->pos.vy = -1400;
        n->pos.vz = freeze_target_pos.vz;
    }
    if (t->frame == 54)
        battle_task_start(freeze_glows_task);
    if (t->frame == 44) {
        n = (FreezeTask *)&D_80162978[battle_task_start(freeze_column_task)];
        n->pos.vx = freeze_target_pos.vx;
        n->pos.vy = 0;
        n->pos.vz = freeze_target_pos.vz;
    }
    if (t->frame == 79)
        D_80162978[battle_task_start(freeze_rings_task)].spawn.pos = t->pos;
    if (t->frame == 39)
        D_80162978[battle_task_start(freeze_snow_task)].spawn.pos = t->pos;
    if (t->frame == 79)
        battle_queue_target_hit(freeze_target_actor);
    if (t->frame == 94) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
    t->frame++;
}

void freeze_target(int target, int arg)
{
    FreezeTask *t;

    freeze_target_actor = target;
    t = (FreezeTask *)&D_80162978[battle_task_start(freeze_target_task)];
    battle_bone_position(target, D_801518E4[target].bone[0], &freeze_target_pos);
    t->pos = freeze_target_pos;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void freeze_flip_task(void)
{
    FreezeTask *t = (FreezeTask *)&D_80162978[D_8015169C];

    freeze_packet = (POLY_FT4 *)freeze_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void freeze_begin(int targets, int arg)
{
    battle_queue_tim(freeze_tim, 0, 0, 0);
    battle_task_start(freeze_flip_task);
    battle_each_target(targets, arg, 0, freeze_target);
}
