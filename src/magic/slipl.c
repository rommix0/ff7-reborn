/* MAGIC/SLIPL.BIN: 0x801B0000-0x801B08C0, then its texture, its model, the sparkle's sprite and the packet buffers. On
 * each target a ring (the model, laid flat) circles round its middle, shrinking in to it while it rises and grows, for
 * 55 frames, the hit at 38; from frame 9 to 31 two sparkles a frame round the target. Sound 0x49. GCC 2.6.3, ASPSX
 * 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A target's ring, and its sparkles' spawner and sparkles (pos and the spread fields only). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short turn;   /* the ring's own */
    short orbit;  /* round the target */
    short radius; /* of the orbit; the spawner's: the sparkles' spread, from -radius */
    short shrink; /* the radius's a frame; the spawner's: the spread's width; a sparkle's: its width */
    short rise;   /* a frame; the spawner's and a sparkle's: the sparkles' height */
    short scale;
    short grow;   /* the scale's a frame */
    short target;
} SliplTask;

typedef struct BattleSprite BattleSprite;

/* battle_draw_sprite's sprite as this file lays it out. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned short tpage, clut;
} SliplSprite;

#define DRAW ((BattleDraw *)0x1F800000)

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
int rand(void);

extern unsigned char slipl_texture[]; /* the texture */
extern unsigned char slipl_ring_model[]; /* the ring */
extern SliplSprite slipl_sparkle; /* the sparkle */
extern MATRIX slipl_sparkle_matrix; /* the sparkle's: its scale */
extern unsigned char slipl_packets0[0xC000], slipl_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *slipl_packet; /* the next free packet */
extern int *slipl_flip; /* the flip task's record */

void slipl_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void slipl_flip_task(void)
{
    slipl_packet = !D_800F8368 ? (unsigned int *)slipl_packets0 : (unsigned int *)slipl_packets1;
    if (D_80162080 < 2)
        *slipl_flip = -1;
}

void slipl_start(int targets, int attacker)
{
    slipl_begin(targets, attacker);
}

/* The ring: fades in over 6 frames and out from 38, turning and circling faster from 32, rising twice as fast and
 * growing half again as fast from 38. */
void slipl_ring_task(void)
{
    SliplTask *t = (SliplTask *)&D_80162978[D_8015169C];
    SVECTOR rot, around, off;
    MATRIX m, w;
    VECTOR scale;
    BattleDraw *d = DRAW;

    rot.vx = 0x800;
    rot.vy = t->turn + 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    around.vx = 0;
    around.vy = t->orbit;
    around.vz = 0;
    RotMatrixYXZ(&around, &w);
    off.vx = t->radius;
    off.vy = 0;
    off.vz = 0;
    ApplyMatrix(&w, &off, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&w, &scale);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    d->model = slipl_ring_model;
    d->flags = 8;
    d->uv = 0;
    d->shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame < 6)
        d->shade -= (6 - t->frame) * 21;
    else if (t->frame >= 38)
        d->shade -= (t->frame - 38) * 7;
    slipl_packet = battle_draw_part(d, D_801517C0->ot, 12, slipl_packet);
    if (t->frame >= 55)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 38)
        battle_queue_target_hit(t->target);
    t->turn -= 0x100;
    if (t->frame >= 32)
        t->turn += (t->frame - 32) * 11;
    t->orbit -= 0x100;
    t->radius -= t->shrink;
    if (t->radius <= 0)
        t->radius = 0;
    t->pos.vy -= t->rise;
    if (t->frame >= 38)
        t->pos.vy -= t->rise;
    t->scale += t->grow;
    if (t->frame >= 38)
        t->scale += t->grow >> 1;
    t->frame++;
}

/* A sparkle: a 7-frame flipbook, stretched by its width and height, facing the camera. */
void slipl_sparkle_task(void)
{
    SliplTask *t = (SliplTask *)&D_80162978[D_8015169C];

    slipl_sparkle.u = t->frame * 32;
    slipl_sparkle_matrix.m[0][0] = t->shrink;
    slipl_sparkle_matrix.m[1][1] = t->rise;
    battle_place_under_camera(&t->pos, -(t->shrink >> 4), &slipl_sparkle_matrix);
    SetRotMatrix(&slipl_sparkle_matrix);
    SetTransMatrix(&slipl_sparkle_matrix);
    slipl_packet = (unsigned int *)battle_draw_sprite((BattleSprite *)&slipl_sparkle, D_801517C0->ot, 12,
                                                    (POLY_FT4 *)slipl_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 7)
        t->state = -1;
}

/* From frame 9 to 31, two sparkles a frame at random round the target. */
void slipl_spawner_task(void)
{
    SliplTask *t;
    SliplTask *s;
    int i;

    if (D_80062D98)
        return;
    t = (SliplTask *)&D_80162978[D_8015169C];
    if (t->frame >= 9) {
        for (i = 0; i < 2; i++) {
            s = (SliplTask *)&D_80162978[battle_task_start(slipl_sparkle_task)];
            s->pos.vx = t->pos.vx + rand() % t->shrink - t->radius;
            s->pos.vy = t->pos.vy + rand() % t->shrink - t->radius;
            s->pos.vz = t->pos.vz + rand() % t->shrink - t->radius;
            s->shrink = s->rise = t->rise;
        }
    }
    if (t->frame >= 31)
        t->state = -1;
    t->frame++;
}

/* The ring and the sparkles' spawner, sized by the target. */
void slipl_target(int target, int attacker);

#ifdef NON_MATCHING
/* Registers: the game clamps each of shrink and rise in a copy of the value (a1 from v1); a dozen clamp forms tried. */
void slipl_target(int target, int attacker)
{
    SliplTask *t = (SliplTask *)&D_80162978[battle_task_start(slipl_ring_task)];
    SliplTask *s;
    SVECTOR unused;
    int n;

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->orbit = 0;
    t->turn = 0;
    t->pos.vy -= t->pos.vy >> 1;
    t->radius = D_801518E4[target].size << 1;
    if (t->radius > 0x76C)
        t->radius = 0x76C;
    n = (short)(t->radius / 38);
    t->shrink = n > 0 ? n : 1;
    n = -(t->pos.vy * 3 / 55);
    t->rise = n < 22 ? 22 : n;
    t->scale = 0x400;
    t->grow = 0xBC;
    t->target = target;
    s = (SliplTask *)&D_80162978[battle_task_start(slipl_spawner_task)];
    s->pos = t->pos;
    s->radius = D_801518E4[target].size;
    s->shrink = s->radius * 2;
    s->rise = D_801518E4[target].shadow_w + D_801518E4[target].shadow_l;
    if (s->rise < 0x1000)
        s->rise = 0x1000;
}
#else
INCLUDE_ASM("asm/magic/slipl/nonmatchings/slipl", slipl_target);
#endif

void slipl_begin(int targets, int attacker)
{
    slipl_flip = (int *)&D_80162978[battle_task_start(slipl_flip_task)];
    battle_queue_tim(slipl_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 1, slipl_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x49);
}
