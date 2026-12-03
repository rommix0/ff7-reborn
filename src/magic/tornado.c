/* MAGIC/TORNADO.BIN: 0x801B0000-0x801B1164, then its texture, two cone models, a sprite and its globals, two pools of
 * 100 swirling pieces and the two packet buffers to 0x801E6A98. Its texture is queued and at each target, 90 frames
 * apart (sound 0x4E): from frame 4 a twister of two cone models grows on the target, turning, for 15 frames, holds,
 * and shrinks away over 30; for 30 frames a piece a frame (and every 5th frame another kind) is thrown in at the
 * ground 5000-6000 out, spiralling in and up round the target for 50 frames, drawn as a trail of fading sprites or a
 * shaded ribbon. The stage dims while it runs; the target is hit on frame 34. GCC 2.6.3, ASPSX 2.21, -G0, divides
 * checked (--expand-div). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its colour as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

/* A swirling piece (0x4C bytes): how far out, how high and at what angle round the target it is, and its last 8
 * places (head the next to write). */
typedef struct {
    short state, frame;
    short radius, height, angle;
    short head;
    SVECTOR trail[8];
} TornadoPiece;

/* The effect at one target: the target and the attacker; the twister: its place. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
} TornadoTask;

/* A ribbon's quad: a POLY_G4 with each colour and code as a word. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    long xy0;
    unsigned int rgbc1;
    long xy1;
    unsigned int rgbc2;
    long xy2;
    unsigned int rgbc3;
    long xy3;
} TornadoQuad;

/* A piece's turn into place, in the scratchpad: a sprite piece's, and a ribbon piece's with its quad's corners. */
typedef struct {
    SVECTOR v, rot;
    MATRIX m;
} TornadoTurn;
typedef struct {
    SVECTOR v, rot;
    SVECTOR corner[4];
    MATRIX m;
} TornadoRibbon;
#define TURN ((TornadoTurn *)0x1F800000)
#define RIBBON ((TornadoRibbon *)0x1F800000)
/* The twister's matrix and scale, in the scratchpad. */
typedef struct {
    MATRIX m;
    VECTOR scale;
} TornadoCone;
#define CONE ((TornadoCone *)0x1F800000)

int rand(void);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void AddPrim(void *ot, void *p);
void battle_ease_start(int to, int n);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern unsigned char D_800F5B70[3]; /* the stage's far colour */
extern unsigned char tornado_tim[];  /* the texture (a TIM) */
extern unsigned char tornado_cone1_model[], tornado_cone2_model[]; /* the twister's two cones */
extern int tornado_ribbon_frames;              /* frames the ribbons have run */
extern BattleSprite tornado_sprite;     /* a sprite piece's trail */
extern BattleDraw tornado_twister_draw;       /* the twister */
extern SVECTOR tornado_twister_rot;          /* its turn */
extern TornadoTask *tornado_sprites_rec, *tornado_ribbons_rec; /* the two pools' tasks */
extern TornadoTask *tornado_twister_rec;     /* the twister's task */
extern SVECTOR tornado_place;          /* the target's place */
extern int tornado_level;              /* the pieces' brightness, 0x1000 full */
extern TornadoPiece tornado_sprite_pool[100]; /* the sprite pieces */
extern TornadoPiece tornado_ribbon_pool[100]; /* the ribbon pieces */
extern unsigned char tornado_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *tornado_packet;            /* the next free packet */

void tornado_begin(int targets, int attacker);

void tornado_start(int targets, int attacker)
{
    tornado_begin(targets, attacker);
}

/* A free sprite piece, cleared, or none. */
TornadoPiece *tornado_sprite_alloc(void)
{
    int i;

    for (i = 0; i < 100; i++)
        if (tornado_sprite_pool[i].state == -1) {
            tornado_sprite_pool[i].state = 0;
            tornado_sprite_pool[i].frame = 0;
            tornado_sprite_pool[i].head = 0;
            return &tornado_sprite_pool[i];
        }
    return 0;
}

/* A sprite piece: three steps a frame of its spiral, each written to its trail; up to 5 of its trail drawn, brighter
 * toward the head; 51 frames. */
void tornado_sprite_piece(TornadoPiece *p)
{
    SVECTOR *rot = &TURN->rot;
    MATRIX *m = &TURN->m;
    SVECTOR *v = &TURN->v;
    MATRIX *at;
    int i, n, k;

    if (!D_80062D98) {
        for (i = 0; i < 3; i++) {
            p->angle += 0x25000 / p->radius;
            p->height -= 15000 / (p->radius - 300);
            p->radius += p->height >> 3 < -109 ? 10 : -100 - (p->height >> 4);
            if (p->radius < 400)
                p->radius = 400;
            v->vx = p->radius;
            v->vy = p->height;
            v->vz = 0;
            rot->vx = 0;
            rot->vz = 0;
            rot->vy = p->angle;
            RotMatrixYXZ(rot, m);
            ApplyMatrixSV(m, v, v);
            p->trail[p->head].vx = v->vx + tornado_place.vx;
            p->trail[p->head].vy = v->vy;
            p->trail[p->head].vz = v->vz + tornado_place.vz;
            p->head = (p->head + 1) & 7;
        }
    }
    n = p->frame;
    if (n >= 6)
        n = 5;
    k = (p->head - n) & 7;
    for (i = 1; i < n; i++) {
        at = battle_place_scaled(&p->trail[k], 0x1000, 0);
        if (at->t[2] >= 1 && at->t[2] < 30000) {
            tornado_sprite.r = tornado_sprite.g = tornado_sprite.b = (i << 7) / 5 * tornado_level >> 12;
            tornado_packet = battle_draw_sprite(&tornado_sprite, D_801517C0->ot, 12, tornado_packet);
        }
        k = (k + 1) & 7;
    }
    if (D_80062D98)
        return;
    if (++p->frame >= 51)
        p->state = -1;
}

void tornado_ribbon_piece(TornadoPiece *p);

/* A ribbon piece: its spiral as a sprite piece's; up to 8 of its trail joined by quads 50 high, brightening toward the
 * head and black at it; 51 frames. */
#ifdef NON_MATCHING
/* The quad's loop: the game passes RotAverage4 the corners from the registers holding them (and keeps the trail index
 * in a0), this C rebuilds the scratchpad addresses; the rest matches. */
void tornado_ribbon_piece(TornadoPiece *p)
{
    SVECTOR *rot = &RIBBON->rot;
    SVECTOR *c0 = &RIBBON->corner[0];
    SVECTOR *c1 = &RIBBON->corner[1];
    SVECTOR *c2 = &RIBBON->corner[2];
    SVECTOR *c3 = &RIBBON->corner[3];
    MATRIX *m = &RIBBON->m;
    SVECTOR *v = &RIBBON->v;
    TornadoQuad *q;
    unsigned int rgbc;
    long z, flag, otz;
    int i, n, k, next, g;

    rgbc = 0x3A000000;
    if (!D_80062D98) {
        for (i = 0; i < 3; i++) {
            p->angle += 0x25000 / p->radius;
            p->height -= 15000 / (p->radius - 300);
            p->radius += p->height >> 3 < -109 ? 10 : -100 - (p->height >> 4);
            if (p->radius < 400)
                p->radius = 400;
            v->vx = p->radius;
            v->vy = p->height;
            v->vz = 0;
            rot->vx = 0;
            rot->vz = 0;
            rot->vy = p->angle;
            RotMatrixYXZ(rot, m);
            ApplyMatrixSV(m, v, v);
            p->trail[p->head].vx = v->vx + tornado_place.vx;
            p->trail[p->head].vy = v->vy;
            p->trail[p->head].vz = v->vz + tornado_place.vz;
            p->head = (p->head + 1) & 7;
        }
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    n = p->frame;
    if (n >= 9)
        n = 8;
    k = (p->head - n) & 7;
    for (i = 1; i < n; i++) {
        c0->vx = c1->vx = p->trail[k].vx;
        c0->vy = p->trail[k].vy - 25;
        c1->vy = p->trail[k].vy + 25;
        c0->vz = c1->vz = p->trail[k].vz;
        next = (k + 1) & 7;
        c2->vx = c3->vx = p->trail[next].vx;
        c2->vy = p->trail[next].vy - 25;
        c3->vy = p->trail[next].vy + 25;
        q = tornado_packet;
        c2->vz = c3->vz = p->trail[next].vz;
        otz = RotAverage4(&RIBBON->corner[0], &RIBBON->corner[1], &RIBBON->corner[2], &RIBBON->corner[3], &q->xy0,
                          &q->xy1, &q->xy2, &q->xy3, &z, &flag);
        if (!(flag & 0x60000)) {
            q->tag = 0x08000000;
            q->rgbc0 = q->rgbc1 = rgbc;
            if (i == n - 1)
                rgbc = 0x3A000000;
            else {
                g = tornado_level << 4 >> 12;
                rgbc += g << 16 | g << 8 | g;
            }
            q->rgbc2 = q->rgbc3 = rgbc;
            AddPrim(D_801517C0->ot + (otz >> 2), q);
            tornado_packet = q + 1;
        }
        k = next;
    }
    if (D_80062D98)
        return;
    if (++p->frame >= 51)
        p->state = -1;
}
#else
INCLUDE_ASM("asm/magic/tornado/nonmatchings/tornado", tornado_ribbon_piece);
#endif

/* A free ribbon piece, cleared, or none. */
TornadoPiece *tornado_ribbon_alloc(void)
{
    int i;

    for (i = 0; i < 100; i++)
        if (tornado_ribbon_pool[i].state == -1) {
            tornado_ribbon_pool[i].state = 0;
            tornado_ribbon_pool[i].frame = 0;
            tornado_ribbon_pool[i].head = 0;
            return &tornado_ribbon_pool[i];
        }
    return 0;
}

/* Runs the sprite pieces; once told to end (state 1) it waits for the last of them. */
void tornado_sprites_task(void)
{
    TornadoTask *t = (TornadoTask *)&D_80162978[D_8015169C];
    int i, live;

    live = 0;
    for (i = 0; i < 100; i++)
        if (tornado_sprite_pool[i].state != -1) {
            tornado_sprite_piece(&tornado_sprite_pool[i]);
            live++;
        }
    if (t->state == 1 && !live)
        t->state = -1;
}

/* Runs the ribbon pieces, the same, counting the frames. */
void tornado_ribbons_task(void)
{
    TornadoTask *t = (TornadoTask *)&D_80162978[D_8015169C];
    int i, live;

    live = 0;
    for (i = 0; i < 100; i++)
        if (tornado_ribbon_pool[i].state != -1) {
            tornado_ribbon_piece(&tornado_ribbon_pool[i]);
            live++;
        }
    if (t->state == 1 && !live)
        t->state = -1;
    if (!D_80062D98)
        tornado_ribbon_frames++;
}

/* The twister: grows over 15 frames and brightens, then shrinks away over 30 and ends. */
void tornado_twister_task(void)
{
    VECTOR *scale = &CONE->scale;
    TornadoTask *t = (TornadoTask *)&D_80162978[D_8015169C];
    MATRIX *m = &CONE->m;
    int f;

    f = t->frame;
    if (f < 15) {
        scale->vy = 0x1500;
        tornado_twister_draw.shade = (f << 7) / 15;
        scale->vx = scale->vz = f * 0x1500 / 15;
    } else if ((f -= 15) < 0) { /* can't happen: f is 15 or more */
        tornado_twister_draw.shade = 0x80;
        scale->vy = scale->vx = scale->vz = 0x1500;
    } else if (f < 30) {
        tornado_twister_draw.shade = -(f << 7) / 30 + 0x80;
        scale->vy = scale->vx = scale->vz = (f << 12) / 30 + 0x1500;
    } else {
        t->state = -1;
        goto end;
    }
    RotMatrixYXZ(&tornado_twister_rot, m);
    ScaleMatrix(m, scale);
    m->t[0] = t->pos.vx;
    m->t[1] = 0;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    tornado_twister_draw.model = tornado_cone1_model;
    tornado_packet = battle_draw_part(&tornado_twister_draw, D_801517C0->ot, 12, tornado_packet);
    tornado_twister_draw.model = tornado_cone2_model;
    tornado_packet = battle_draw_part(&tornado_twister_draw, D_801517C0->ot, 12, tornado_packet);
    if (!D_80062D98) {
        tornado_twister_rot.vy += 0x80;
        t->frame++;
    }
end:;
}

/* The effect at one target: the pools' tasks and the twister at 4, pieces thrown in for 30 frames, the brightness
 * fading over 15 more, the hit at 34; 50 frames. */
void tornado_main_task(void)
{
    TornadoTask *t = (TornadoTask *)&D_80162978[D_8015169C];
    TornadoPiece *p;
    int n;

    if (D_80062D98)
        return;
    if (t->frame == 4) {
        tornado_sprites_rec = (TornadoTask *)&D_80162978[battle_task_start(tornado_sprites_task)];
        tornado_sprites_rec->state = 0;
        tornado_ribbons_rec = (TornadoTask *)&D_80162978[battle_task_start(tornado_ribbons_task)];
        tornado_ribbons_rec->state = 0;
        tornado_twister_rec = (TornadoTask *)&D_80162978[battle_task_start(tornado_twister_task)];
        tornado_twister_rec->pos = tornado_place;
    }
    if (t->frame == 34)
        battle_queue_target_hit(t->target);
    if (!t->frame) {
        battle_ease_start(0x400, 4);
        D_800F5B70[0] = 0;
        D_800F5B70[1] = 0;
        D_800F5B70[2] = 0;
    }
    n = t->frame - 4;
    if (n >= 0) {
        if (n < 30) {
            if (n % 5 == 0 && (p = tornado_ribbon_alloc())) {
                p->radius = rand() % 1000 + 5000;
                p->height = 0;
                p->angle = rand() & 0xFFF;
            }
            if ((p = tornado_sprite_alloc())) {
                p->radius = rand() % 1000 + 5000;
                p->height = 0;
                p->angle = rand() & 0xFFF;
                p->state = 0;
            }
        } else if ((n = t->frame - 34) < 15)
            tornado_level = -(n << 12) / 15 + 0x1000;
        else {
            tornado_sprites_rec->state = -1;
            tornado_ribbons_rec->state = -1;
        }
    }
    if (t->frame == 49)
        t->state = -1;
    t->frame++;
}

/* A target: the pools emptied, its place, and its task. */
void tornado_target(int target, int attacker)
{
    TornadoTask *t;
    int i;

    for (i = 0; i < 100; i++)
        tornado_sprite_pool[i].state = -1;
    for (i = 0; i < 100; i++)
        tornado_ribbon_pool[i].state = -1;
    battle_bone_position(target, D_801518E4[target].bone[0], &tornado_place);
    tornado_place.vy = 0;
    tornado_level = 0x1000;
    t = (TornadoTask *)&D_80162978[battle_task_start(tornado_main_task)];
    t->target = target;
    t->attacker = attacker;
    battle_sound(0x20, battle_pan_of(&tornado_place), 0x4E);
}

/* Swaps the packet buffers each frame; when it's the last task running, eases the stage back and ends. */
void tornado_flip_task(void)
{
    TornadoTask *t = (TornadoTask *)&D_80162978[D_8015169C];

    tornado_packet = tornado_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

void tornado_begin(int targets, int attacker)
{
    battle_queue_tim(tornado_tim, 0, 0, 0);
    battle_task_start(tornado_flip_task);
    battle_each_target(targets, attacker, 0x5A, tornado_target);
}
