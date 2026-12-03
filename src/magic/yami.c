/* MAGIC/YAMI.BIN: 0x801B0000-0x801B0DD8, then its texture, ten models of a growing shape, sprites and packet buffers.
 * At each target a dark shape flies from the attacker's bone to the target in 15 frames, growing through its ten
 * models and trailed by a sprite, sparks and (from frame 20) a beam of 12 sprites; three flashes on the target at 0x21
 * and 16 sprites burst out at 0x23 with the hit and effect 0xFA. Effect 0x82 on the attacker as it starts. Needs
 * MASPSXFLAGS=--expand-div (its divide carries break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way: the shape (pos, vel, ry its heading, fall its arc's pull), a sprite
 * (pos, vel) and the target's task (pos the attacker's bone, vel the target's). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short ry;
    short pad16;
    short spin; /* a sprite's: set, never read */
    short fall;
    short target;
} YamiTask;

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void AddPrim(void *ot, void *p);
void SetTile1(void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char yami_texture[]; /* the texture */
extern int yami_shape_sprite_frames; /* the shape's sprite's frame count */
extern int yami_burst_frames; /* a burst sprite's frame count */
extern int yami_flash_frames; /* the flash's frame count */
extern BattleSpriteSet yami_sprites[2]; /* the flash, a burst sprite */
extern VECTOR yami_shape_scale; /* the shape's scale */
extern BattleDraw yami_shape_draw; /* the shape */
extern BattleSpriteSet yami_shape_sprite; /* the shape's sprite */
extern BattleSpriteSet yami_beam_sprite; /* the beam's */
extern void *yami_shape_models[10]; /* the shape's models, growing */
extern unsigned char yami_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *yami_packet; /* the next free packet */

void yami_begin(int targets, int attacker);

void yami_start(int targets, int attacker)
{
    yami_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void yami_flip_task(void)
{
    YamiTask *t = (YamiTask *)&D_80162978[D_8015169C];

    yami_packet = yami_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A flash on the target, its flipbook once. */
void yami_flash_task(void)
{
    YamiTask *t = (YamiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    yami_sprites[0].frame = t->frame;
    yami_packet = battle_draw_sprite_set(&yami_sprites[0], D_801517C0->ot, 12, yami_packet);
    if (D_80062D98)
        return;
    if (++t->frame == yami_flash_frames)
        t->state = -1;
}

/* A burst sprite drifting by vel, drawn additive, its flipbook once. */
void yami_burst_task(void)
{
    YamiTask *t = (YamiTask *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, 0x4000, 0);

    yami_sprites[1].frame = t->frame;
    if (m->t[2] > 0) {
        /* the game hands the mode the OT entry's link, not the entry's address */
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        yami_packet = battle_draw_sprite_set(&yami_sprites[1], D_801517C0->ot, 12, yami_packet);
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == yami_burst_frames)
        t->state = -1;
}

/* The shape: grows through its models from frame 10, a sprite ahead of it, a beam behind from 20, sparks round the
 * sprite; flies an eighth of vel a frame on an arc to 20, then on at vel, sinking; 33 frames. */
void yami_shape_task(void)
{
    YamiTask *t = (YamiTask *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    SVECTOR r, p, q, d;
    long flag, sz, z;
    TILE_1 *tile;
    short i, c;

    r.vy = r.vx = -0x400;
    r.vz = 0;
    RotMatrix(&r, &m);
    RotMatrixY(t->ry, &m);
    ScaleMatrix(&m, &yami_shape_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    if (t->frame < 10)
        c = 0;
    else if (t->frame < 19)
        c = t->frame - 10;
    else
        c = 9;
    yami_shape_draw.model = yami_shape_models[c];
    SetFarColor(0, 0, 0);
    yami_packet = battle_draw_part(&yami_shape_draw, D_801517C0->ot, 12, yami_packet);
    r.vy = t->ry;
    r.vx = r.vz = 0;
    p.vx = p.vy = 0;
    p.vz = -100;
    RotMatrixYXZ(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&p, &p, &flag);
    battle_place_scaled(&p, 0x2000, 0);
    yami_shape_sprite.frame = t->frame % yami_shape_sprite_frames;
    yami_packet = battle_draw_sprite_set(&yami_shape_sprite, D_801517C0->ot, 12, yami_packet);
    if (t->frame >= 20) {
        q.vx = p.vx;
        q.vy = p.vy;
        q.vz = p.vz;
        d.vx = -rsin(t->ry) * (t->frame % 2 * 100 + 100) >> 12;
        d.vz = -rcos(t->ry) * (t->frame % 2 * 100 + 100) >> 12;
        for (i = 0; i < 12; i++) {
            battle_place_scaled(&q, 0x2000, 0);
            yami_beam_sprite.frame = i >> 1;
            yami_packet = battle_draw_sprite_set(&yami_beam_sprite, D_801517C0->ot, 12, yami_packet);
            q.vx += d.vx;
            q.vz += d.vz;
        }
    }
    if (D_80062D98)
        return;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 10; i++) {
        q.vx = p.vx + rand() % 400 - 200;
        q.vy = p.vy + rand() % 400 - 200;
        q.vz = p.vz + rand() % 400 - 200;
        tile = yami_packet;
        SetTile1(tile);
        tile->code = 0x6A;
        z = RotTransPers(&q, (long *)&tile->x0, &sz, &flag);
        if (z > 0) {
            tile->r0 = 0x80;
            tile->g0 = 0x40;
            tile->b0 = 0x20;
            AddPrim(&D_801517C0->ot[z >> 2], tile);
            yami_packet = tile + 1;
        }
    }
    if (t->frame < 20) {
        t->pos.vx += t->vel.vx >> 3;
        t->pos.vy += (t->vel.vy >> 3) + t->fall;
        t->pos.vz += t->vel.vz >> 3;
        t->fall--;
    }
    if (t->frame >= 20) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy - 10;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame == 0x21)
        t->state = -1;
}

/* A target's task: starts the shape from the attacker's bone, the flashes at 0x21, the burst, the hit and effect
 * 0xFA at 0x23; 45 frames. */
void yami_target_task(void)
{
    BattleTask *tasks;
    YamiTask *t, *s;
    SVECTOR unused;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    MATRIX *mp;
    short i, a;

    tasks = D_80162978;
    t = (YamiTask *)&tasks[D_8015169C];
    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (YamiTask *)&tasks[battle_task_start(yami_shape_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->ry = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        s->vel.vx = (t->vel.vx - t->pos.vx) / 15;
        s->vel.vy = (t->vel.vy - t->pos.vy) / 15;
        s->vel.vz = (t->vel.vz - t->pos.vz) / 15;
        s->fall = 20;
    }
    if (t->frame == 0x23) {
        for (i = 0; i < 16; i++) {
            s = (YamiTask *)&D_80162978[battle_task_start(yami_burst_task)];
            s->pos.vx = t->vel.vx;
            s->pos.vy = t->vel.vy;
            s->pos.vz = t->vel.vz;
            a = rand() % 4096;
            v.vx = (unsigned)(rcos(a) * 15) >> 10;
            v.vy = (unsigned)(rsin(a) * 15) >> 10;
            v.vz = 0;
            r.vz = 0;
            r.vx = 0;
            r.vy = i << 8;
            mp = &m;
            RotMatrixYXZ(&r, mp);
            mp->t[0] = mp->t[1] = mp->t[2] = 0;
            SetRotMatrix(mp);
            SetTransMatrix(mp);
            RotTransSV(&v, &s->vel, &flag);
            s->spin = rand() % 4096;
        }
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0xFA, t->target, 0x40);
    }
    if (t->frame == 0x21) {
        for (i = 0; i < 3; i++) {
            s = (YamiTask *)&D_80162978[battle_task_start(yami_flash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
            s->pos.vx += rand() % 1000 - 500;
            s->pos.vy += rand() % 1000 - 500;
            s->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++t->frame == 0x2D)
        t->state = -1;
}

void yami_target(int target, int attacker)
{
    YamiTask *t = (YamiTask *)&D_80162978[battle_task_start(yami_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
}

void yami_begin(int targets, int attacker)
{
    battle_task_start(yami_flip_task);
    battle_queue_tim(yami_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, yami_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x82, attacker, 0x40);
}
