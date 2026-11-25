/* MAGIC/DAICHI.BIN: 0x801B0000-0x801B0BB0, then its texture, sprite set and camera data. Two ribbons of earth spiral
 * out from under each target, opposite ways, throwing up dust, while sound 0x1DB plays panned to the targets; the
 * target is hit on frame 15. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

int rsin(int a);
int rcos(int a);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void AddPrim(void *ot, void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);

/* A ribbon: the last 21 points of its spiral, a ring. */
typedef struct {
    short head; /* where the next point goes */
    short count; /* the points drawn */
    SVECTOR pts[21];
} DaichiRibbon;

/* A ribbon's quad: a POLY_FT4 with its UVs as halfwords. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc;
    long xy0;
    unsigned short uv0, clut;
    long xy1;
    unsigned short uv1, tpage;
    long xy2;
    unsigned short uv2, pad2;
    long xy3;
    unsigned short uv3, pad3;
} DaichiQuad;

/* What a ribbon's drawing keeps in the scratchpad. */
typedef struct {
    SVECTOR v[4];
    long otz;
    long p;
    long flag;
    unsigned int rgbc;
} DaichiScratch;

/* A target's task: +0 is the target, not a state, until it ends. */
typedef struct {
    short target, frame;
    int pad4;
    SVECTOR pos;
} DaichiTarget;

/* A ribbon's task: spirals out from pos, two points a frame. */
typedef struct {
    short state, frame;
    DaichiRibbon *ribbon;
    SVECTOR pos;
    short radius, step;
    short angle;
} DaichiSpiral;

/* A puff of dust. */
typedef struct {
    short state, frame;
    int pad4;
    SVECTOR pos;
} DaichiDust;

extern unsigned char daichi_texture[]; /* the texture */
extern unsigned char daichi_dust_sprites[]; /* the dust's sprites: [0] its frames */
extern unsigned char daichi_camera[]; /* the camera's script */
extern int daichi_ribbons_used; /* the ribbons started */
extern BattleSpriteSet daichi_dust_set; /* the dust */
extern DaichiScratch *daichi_scratch; /* the scratchpad */
extern SVECTOR *daichi_scratch_point; /* the scratchpad: the newest point */
extern int daichi_pair_angle; /* the next ribbon pair's angle */
extern unsigned char daichi_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *daichi_packet; /* the next free packet */
extern DaichiRibbon daichi_ribbons[];

void daichi_begin(int targets, int attacker);

unsigned char *daichi_start(int targets, int attacker)
{
    daichi_begin(targets, attacker);
    return daichi_camera;
}

/* A puff of dust: its sprites play once. */
void daichi_dust_task(void)
{
    DaichiDust *d = (DaichiDust *)&D_80162978[D_8015169C];

    battle_place_scaled(&d->pos, 0x1000, 0);
    daichi_dust_set.frame = d->frame;
    daichi_packet = battle_draw_sprite_set(&daichi_dust_set, D_801517C0->ot, 12, daichi_packet);
    if (D_80062D98)
        return;
    if (++d->frame >= daichi_dust_sprites[0])
        d->state = -1;
}

/* Draws a ribbon: a quad 200 high between each point and the next, its ends faded by the UVs; fade 0x1000 is full. */
void daichi_ribbon_draw(DaichiRibbon *r, int fade)
{
    DaichiQuad *q;
    int i, j, k, c, n;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    c = fade * 128 >> 12;
    daichi_scratch->rgbc = c << 16 | 0x2E000000 | c << 8 | c;
    q = daichi_packet;
    n = r->count - 21;
    j = (r->head - n - 1) % 21;
    for (i = 0; i < r->count; i++) {
        daichi_scratch->v[0].vx = r->pts[j].vx;
        daichi_scratch->v[0].vy = r->pts[j].vy - 100;
        daichi_scratch->v[0].vz = r->pts[j].vz;
        daichi_scratch->v[1].vx = r->pts[j].vx;
        daichi_scratch->v[1].vy = r->pts[j].vy + 100;
        daichi_scratch->v[1].vz = r->pts[j].vz;
        k = (j + 1) % 21;
        daichi_scratch->v[2].vx = r->pts[k].vx;
        daichi_scratch->v[2].vy = r->pts[k].vy - 100;
        daichi_scratch->v[2].vz = r->pts[k].vz;
        daichi_scratch->v[3].vx = r->pts[k].vx;
        daichi_scratch->v[3].vy = r->pts[k].vy + 100;
        daichi_scratch->v[3].vz = r->pts[k].vz;
        daichi_scratch->otz = RotAverage4(&daichi_scratch->v[0], &daichi_scratch->v[1], &daichi_scratch->v[2], &daichi_scratch->v[3], &q->xy0, &q->xy1, &q->xy2, &q->xy3, &daichi_scratch->p,
                             &daichi_scratch->flag);
        if (!(daichi_scratch->flag & 0x60000)) {
            q->tag = 0x09000000;
            q->rgbc = daichi_scratch->rgbc;
            if (!i) {
                q->uv0 = 0x3F40;
                q->uv1 = 0x3F7F;
                q->uv2 = 0x0040;
                q->uv3 = 0x007F;
            } else if (i == r->count - 1) {
                q->uv0 = 0x0040;
                q->uv1 = 0x007F;
                q->uv2 = 0x3F40;
                q->uv3 = 0x3F7F;
            } else {
                q->uv0 = 0x0000;
                q->uv1 = 0x003F;
                q->uv2 = 0x3F00;
                q->uv3 = 0x3F3F;
            }
            q->clut = 0x7848;
            q->tpage = 0x2D;
            AddPrim(&D_801517C0->ot[daichi_scratch->otz >> 2], q);
            q++;
        }
        j = k;
    }
    daichi_packet = q;
}

/* A ribbon: for 30 frames it grows and spirals out, then for 60 it rises and shrinks away; a puff of dust at its
 * head each frame. */
void daichi_ribbon_task(void)
{
    DaichiSpiral *t = (DaichiSpiral *)&D_80162978[D_8015169C];
    DaichiDust *d;
    int i, y, n;
    int fade; /* not set while paused: the game draws with whatever its register holds */

    if (!t->frame) {
        t->ribbon->pts[0].vx = t->radius * rcos(t->angle) >> 12;
        t->ribbon->pts[0].vy = 0;
        t->ribbon->pts[0].vz = -t->radius * rsin(t->angle) >> 12;
        t->ribbon->count = 0;
        t->ribbon->head = 1;
    }
    if (!D_80062D98) {
        for (i = 0; i < 2; i++) {
            t->angle += 0x1F400 / t->radius;
            if (t->frame < 30) {
                n = (t->frame << 12) / 30;
                t->radius += t->step;
                y = 0;
                if (t->ribbon->count < 20)
                    t->ribbon->count++;
                fade = n;
            } else if (t->frame - 30 < 60) {
                n = ((t->frame - 30) << 12) / 60;
                y = -(n * 2000) >> 12;
                if (t->frame - 30 > 40 && t->ribbon->count > 0)
                    t->ribbon->count--;
                fade = (t->ribbon->count << 12) / 20;
            } else {
                t->state = -1;
                return;
            }
            t->ribbon->pts[t->ribbon->head].vx = daichi_scratch_point->vx = t->pos.vx + (t->radius * rcos(t->angle) >> 12);
            t->ribbon->pts[t->ribbon->head].vy = daichi_scratch_point->vy = y;
            t->ribbon->pts[t->ribbon->head].vz = daichi_scratch_point->vz = t->pos.vz - (t->radius * rsin(t->angle) >> 12);
            t->ribbon->head = (t->ribbon->head + 1) % 21;
            t->frame++;
        }
        for (i = 0; i < 1; i++) {
            d = (DaichiDust *)&D_80162978[battle_task_start(daichi_dust_task)];
            d->pos.vx = daichi_scratch_point->vx + (rand() % 600 - 300);
            d->pos.vy = daichi_scratch_point->vy + (rand() % 600 - 300);
            d->pos.vz = daichi_scratch_point->vz + (rand() % 600 - 300);
        }
    }
    daichi_ribbon_draw(t->ribbon, fade);
}

/* A target's task: starts its two ribbons, turned a half-turn from the last pair's, and hits it on frame 15. */
void daichi_target_task(void)
{
    DaichiTarget *t = (DaichiTarget *)&D_80162978[D_8015169C];
    DaichiSpiral *s;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (DaichiSpiral *)&D_80162978[battle_task_start(daichi_ribbon_task)];
        s->pos = t->pos;
        s->radius = 3000;
        s->step = -83;
        s->ribbon = &daichi_ribbons[daichi_ribbons_used];
        s->angle = daichi_pair_angle;
        daichi_ribbons_used++;
        if (!t->frame) {
            s = (DaichiSpiral *)&D_80162978[battle_task_start(daichi_ribbon_task)];
            s->pos = t->pos;
            s->radius = -3000;
            s->step = 83;
            s->ribbon = &daichi_ribbons[daichi_ribbons_used++];
            s->angle = daichi_pair_angle;
            daichi_pair_angle ^= 0x800;
        }
    }
    if (t->frame == 15) {
        battle_queue_target_hit(t->target);
        if (t->frame == 15)
            t->target = -1;
    }
    t->frame++;
}

void daichi_target(int target, int arg)
{
    DaichiTarget *t = (DaichiTarget *)&D_80162978[battle_task_start(daichi_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void daichi_flip_task(void)
{
    DaichiTarget *t = (DaichiTarget *)&D_80162978[D_8015169C];

    daichi_packet = daichi_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->target = -1;
}

void daichi_begin(int targets, int attacker)
{
    SVECTOR unused; /* the game's frame has 8 bytes no code uses */

    battle_queue_tim(daichi_texture, 0, 0, 0);
    battle_task_start(daichi_flip_task);
    battle_each_target(targets, attacker, 0, daichi_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1DB);
}
