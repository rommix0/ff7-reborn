/* MAGIC/SMOG2.BIN: 0x801B0000-0x801B0F00, then its texture, the splashes' flipbooks and sprite sets, then its packet
 * buffers. At each target, 4 frames apart: a trail of 6 puffs, from small to big, flies from the attacker's hand at the
 * target over 8 frames; at frame 8 a burst of splashes and 12 wavy clouds of smoke spreading out and fading over 20
 * frames; splashes on the target from frame 9 to 27, the hit at 25. Sound 0x8A. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A target's task: from the attacker's hand to the target. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[2];
    short target;
} Smog2Target;

/* A puff, a splash or a cloud. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz; /* per frame */
    short pad12;
    short size; /* a puff's, an index into its sizes */
    short kind; /* a splash's flipbook; a cloud's wave, its angle */
} Smog2Part;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);
int rand(void);
int rsin(int a);

extern unsigned char smog2_texture[]; /* the texture */
extern BattleSpriteSet smog2_splash; /* the splash */
extern short smog2_splash_scales[]; /* its scale by kind */
extern int *smog2_splash_flipbooks[]; /* its flipbooks by kind; [1] of each is its frame count */
extern BattleSpriteSet smog2_puff; /* the puff */
extern short smog2_puff_sizes[]; /* the puffs' sizes */
extern unsigned char smog2_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *smog2_packet; /* the next free packet */

void smog2_begin(int targets, int attacker);

void smog2_start(int targets, int attacker)
{
    smog2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void smog2_flip_task(void)
{
    Smog2Target *t = (Smog2Target *)&D_80162978[D_8015169C];

    smog2_packet = (POLY_FT4 *)smog2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash; its flipbook once through. */
void smog2_splash_task(void)
{
    Smog2Part *p = (Smog2Part *)&D_80162978[D_8015169C];

    battle_place_scaled(&p->pos, smog2_splash_scales[p->kind], 0);
    smog2_splash.frame = p->frame;
    smog2_splash.data = (unsigned char *)smog2_splash_flipbooks[p->kind];
    smog2_packet = battle_draw_sprite_set(&smog2_splash, D_801517C0->ot, 12, smog2_packet);
    if (D_80062D98)
        return;
    if (++p->frame == smog2_splash_flipbooks[p->kind][1])
        p->state = -1;
}

/* A cloud: 8 strips of the texture's 128x128 at (0x3C0, 0), each shifted sideways by a sine wave so the cloud
 * wobbles, in the shade's grey, drawn through the matrix set. */
void smog2_draw_cloud(short radius, short angle, short step, short shade)
{
    SVECTOR v0, v1, v2, v3;
    long p, flag;
    unsigned short clut, tpage;
    unsigned int rgbc;
    POLY_FT4 *q;
    short i;
    int x0, x1, otz;

    rgbc = 0x2E000000 | shade << 16 | shade << 8 | shade;
    tpage = GetTPage(0, 1, 0x3C0, 0);
    clut = GetClut(0x80, 0x1E3);
    q = smog2_packet;
    for (i = 0; i < 8; i++) {
        x0 = rsin(angle + i * step) * radius >> 12;
        x1 = rsin(angle + (i + 1) * step) * radius >> 12;
        /* the game stores the corners unscaled, then again 8 times larger */
        v0.vx = x0 - 64;
        v1.vx = x0 + 64;
        v0.vy = v1.vy = i * 16 - 64;
        v2.vx = x1 - 64;
        v3.vx = x1 + 64;
        v2.vy = v3.vy = (i + 1) * 16 - 64;
        v0.vx = (x0 - 64) * 8;
        v1.vx = (x0 + 64) * 8;
        v0.vy = (i * 16 - 64) * 8;
        v1.vy = (i * 16 - 64) * 8;
        v2.vx = (x1 - 64) * 8;
        v3.vx = (x1 + 64) * 8;
        v2.vy = ((i + 1) * 16 - 64) * 8;
        v3.vy = ((i + 1) * 16 - 64) * 8;
        v0.vz = v1.vz = v2.vz = v3.vz = 0;
        otz = RotTransPers4(&v0, &v1, &v2, &v3, (long *)&q->x0, (long *)&q->x1, (long *)&q->x2, (long *)&q->x3, &p,
                            &flag);
        if (otz > 0) {
            q->tag = 0x09000000;
            *(unsigned int *)&q->r0 = rgbc;
            q->u1 = q->u3 = 0x80;
            q->v0 = q->v1 = i * 16;
            q->u0 = q->u2 = 0;
            q->v2 = q->v3 = (i + 1) * 16;
            q->tpage = tpage;
            q->clut = clut;
            addPrim(D_801517C0->ot + (otz >> 2), q);
            q++;
        }
    }
    smog2_packet = q;
}

/* A cloud flying out and slowing, fading over 20 frames. */
void smog2_cloud_task(void)
{
    Smog2Part *p = (Smog2Part *)&D_80162978[D_8015169C];

    battle_place_scaled(&p->pos, 0x1800, 0);
    smog2_draw_cloud(8, p->kind, 800, 120 - p->frame * 6);
    p->kind += 0x100;
    if (D_80062D98)
        return;
    p->pos.vx += p->vx;
    p->pos.vy += p->vy;
    p->pos.vz += p->vz;
    p->vx -= p->vx / 8;
    p->vy -= p->vy / 8;
    p->vz -= p->vz / 8;
    if (++p->frame == 20)
        p->state = -1;
}

/* A puff of the trail, its size by its place in it, fading over its 8 frames. */
void smog2_puff_task(void)
{
    Smog2Part *p = (Smog2Part *)&D_80162978[D_8015169C];

    battle_place_scaled(&p->pos, (short)(smog2_puff_sizes[p->size] * 3 >> 1), 0);
    smog2_puff.r = smog2_puff.g = smog2_puff.b = 0x80 - p->frame * 4;
    smog2_packet = battle_draw_sprite_set(&smog2_puff, D_801517C0->ot, 12, smog2_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vx;
    p->pos.vy += p->vy;
    p->pos.vz += p->vz;
    if (++p->frame == 8)
        p->state = -1;
}

/* A target's run, 30 frames. */
void smog2_target_task(void)
{
    Smog2Target *t = (Smog2Target *)&D_80162978[D_8015169C];
    Smog2Part *p;
    MATRIX m;
    SVECTOR d, s;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        d.vx = t->to.vx - t->from.vx;
        d.vy = t->to.vy - t->from.vy;
        d.vz = t->to.vz - t->from.vz;
        battle_look_matrix(&d, &m);
        s.vx = 0;
        s.vy = 0;
        s.vz = 300;
        ApplyMatrixSV(&m, &s, &s);
        for (i = 0; i < 6; i++) {
            p = (Smog2Part *)&D_80162978[battle_task_start(smog2_puff_task)];
            p->vx = d.vx / 14;
            p->vy = d.vy / 14;
            p->vz = d.vz / 14;
            p->pos.vx = t->from.vx + s.vx * (6 - i);
            p->pos.vy = t->from.vy + s.vy * (6 - i);
            p->pos.vz = t->from.vz + s.vz * (6 - i);
            p->size = i;
        }
    }
    if (t->frame == 8) {
        p = (Smog2Part *)&D_80162978[battle_task_start(smog2_splash_task)];
        p->pos.vx = t->to.vx + rand() % 600 - 300;
        p->pos.vy = t->to.vy + rand() % 600 - 300;
        p->pos.vz = t->to.vz + rand() % 600 - 300;
        p->kind = 1;
        for (i = 0; i < 4; i++) {
            p = (Smog2Part *)&D_80162978[battle_task_start(smog2_splash_task)];
            p->pos.vx = t->to.vx + rand() % 1200 - 600;
            p->pos.vy = t->to.vy + rand() % 1200 - 600;
            p->pos.vz = t->to.vz + rand() % 1200 - 600;
            p->kind = 0;
        }
        for (i = 0; i < 12; i++) {
            p = (Smog2Part *)&D_80162978[battle_task_start(smog2_cloud_task)];
            p->pos.vx = t->to.vx;
            p->pos.vy = t->to.vy;
            p->pos.vz = t->to.vz;
            s.vx = 0;
            s.vy = 0;
            s.vz = 200;
            d.vx = rand() % 4096;
            d.vy = rand() % 4096;
            d.vz = 0;
            RotMatrixYXZ(&d, &m);
            ApplyMatrixSV(&m, &s, (SVECTOR *)&p->vx);
            p->kind = 0;
        }
    }
    if (t->frame >= 9 && t->frame < 28) {
        p = (Smog2Part *)&D_80162978[battle_task_start(smog2_splash_task)];
        p->pos.vx = t->to.vx + rand() % 1000 - 500;
        p->pos.vy = t->to.vy + rand() % 1000 - 500;
        p->pos.vz = t->to.vz + rand() % 1000 - 500;
        p->kind = 6;
        p = (Smog2Part *)&D_80162978[battle_task_start(smog2_splash_task)];
        p->pos.vx = t->to.vx + rand() % 1000 - 500;
        p->pos.vy = t->to.vy + rand() % 1000 - 500;
        p->pos.vz = t->to.vz + rand() % 1000 - 500;
        p->kind = rand() % 4 + 2;
    }
    if (t->frame == 25)
        battle_queue_target_hit(t->target);
    if (++t->frame == 30)
        t->state = -1;
}

void smog2_target(int target, int attacker)
{
    Smog2Target *t = (Smog2Target *)&D_80162978[battle_task_start(smog2_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void smog2_begin(int targets, int attacker)
{
    battle_task_start(smog2_flip_task);
    battle_queue_tim(smog2_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, smog2_target);
    battle_play_effect_at_actor(0x8A, attacker, 0x40);
}
