/* MAGIC/IYASHI.BIN: 0x801B0000-0x801B0E3C, then the model file the entry returns, its texture, sprites and packet
 * buffers. From frame 11 a halo spins between the attacker's bones 12 and 17 for 50 frames and ribbons of light
 * swirl up and out from the attacker, one every 4 frames, each a fading trail of its last 8 places; at frame 52 each
 * target gets 30 frames of sparkles spiralling up it, then is hit. Sound 0x22. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div (the ribbons' divides carry break checks), -G0. */

#include "magic.h"

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data; /* the frames from +8; +4 their count */
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A sprite as battle_draw_sprite draws it (BATTLE.X's), its texture corner and size as bytes. */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* libgpu's POLY_G4, its colours as words. */
typedef struct {
    unsigned int tag;
    unsigned int c0;
    long xy0;
    unsigned int c1;
    long xy1;
    unsigned int c2;
    long xy2;
    unsigned int c3;
    long xy3;
} IyashiG4;

/* A ribbon of the file's own pool (92 bytes, iyashi_ribbons[100]): flies at vel turned by angle, slowing; trail its
 * last 8 places, head the next to write. Its ribbon grows over 8 frames and shrinks from frame 12 to 20. */
typedef struct {
    short active;
    short head;
    short angle, spin;
    short age;
    short padA;
    SVECTOR vel;
    short pad14[4];
    SVECTOR trail[8];
} IyashiRibbon;

typedef struct {
    short state, frame;
} IyashiTask;

/* The halo between the attacker's two bones. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
} IyashiHalo;

/* A sparkle: one of two flipbooks, played once. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
    short pad10[2];
    unsigned char *flipbook;
    short scale;
} IyashiSparkle;

/* A target's task: 30 frames of sparkles, off from its place turned by angle, rising. */
typedef struct {
    short state, frame;
    short actor;
    short pad6;
    SVECTOR off;
    short angle, spin;
} IyashiTarget;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, void *p);
int battle_pan_of(SVECTOR *v);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void AddPrim(void *ot, void *p);

extern BattleSections iyashi_model;        /* the model file */
extern unsigned char iyashi_texture[];       /* the texture */
extern unsigned char iyashi_sparkle_book_a[], iyashi_sparkle_book_b[]; /* the sparkles' flipbooks */
extern SVECTOR iyashi_halo_offset;               /* the halo's place off each bone */
extern BattleDraw iyashi_halo_draw;            /* the halo */
extern BattleSpriteSet iyashi_sparkle_sprite;       /* the sparkle */
extern SVECTOR iyashi_sparkle_turn;               /* the sparkles' turn */
extern BattleSprite iyashi_flash_sprite;          /* the flash */
extern SVECTOR iyashi_ribbon_turn;               /* the ribbons' turn */
extern int iyashi_attacker;                   /* the attacker */
extern BattleModel *iyashi_attacker_model;          /* its model; nothing reads it */
extern SVECTOR *iyashi_attacker_place;              /* its place */
extern int iyashi_targets;                   /* the targets */
extern IyashiRibbon iyashi_ribbons[100];
extern unsigned char iyashi_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *iyashi_packet;                 /* the next free packet */

void iyashi_begin(int targets, int attacker);

BattleSections *iyashi_start(int targets, int attacker)
{
    iyashi_begin(targets, attacker);
    return &iyashi_model;
}

/* The halo: grows over 10 frames, holds 30, shrinks over 10. */
void iyashi_halo_task(void)
{
    IyashiHalo *t = (IyashiHalo *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR a, b;
    long flag;
    int f, scale;

    battle_matrix_relative(&D_800FA63C.m, &D_801518E4[iyashi_attacker].bones[12].m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&iyashi_halo_offset, &a, &flag);
    battle_matrix_relative(&D_800FA63C.m, &D_801518E4[iyashi_attacker].bones[17].m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&iyashi_halo_offset, &b, &flag);
    t->pos.vx = (a.vx + b.vx) / 2;
    t->pos.vy = (a.vy + b.vy) / 2;
    t->pos.vz = (a.vz + b.vz) / 2;
    f = t->frame;
    if (f < 10) {
        scale = (f << 11) / 10;
    } else if ((f -= 10) < 30) {
        scale = 0x800;
    } else if ((f -= 30) < 10) {
        scale = -(f << 11) / 10 + 0x800;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, (short)scale, 0);
    iyashi_packet = battle_draw_part(&iyashi_halo_draw, D_801517C0->ot, 12, iyashi_packet);
    if (!D_80062D98)
        t->frame++;
}

void iyashi_sparkle_task(void)
{
    IyashiSparkle *t = (IyashiSparkle *)&D_80162978[D_8015169C];

    iyashi_sparkle_sprite.data = t->flipbook;
    iyashi_sparkle_sprite.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, 0);
    iyashi_packet = battle_draw_sprite_set(&iyashi_sparkle_sprite, D_801517C0->ot, 12, iyashi_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= ((int *)t->flipbook)[1])
        t->state = -1;
}

void iyashi_target_task(void)
{
    IyashiTarget *t = (IyashiTarget *)&D_80162978[D_8015169C];
    IyashiSparkle *k;
    MATRIX m;
    SVECTOR v;

    if (D_80062D98)
        return;
    iyashi_sparkle_turn.vy = t->angle;
    RotMatrixYXZ(&iyashi_sparkle_turn, &m);
    ApplyMatrixSV(&m, &t->off, &v);
    v.vx += D_801518E4[t->actor].node.pos.vx;
    v.vy += D_801518E4[t->actor].node.pos.vy;
    v.vz += D_801518E4[t->actor].node.pos.vz;
    k = (IyashiSparkle *)&D_80162978[battle_task_start(iyashi_sparkle_task)];
    k->pos = v;
    if (t->frame & 1)
        k->flipbook = iyashi_sparkle_book_a;
    else
        k->flipbook = iyashi_sparkle_book_b;
    k->scale = 0x1000;
    t->angle = (t->angle + t->spin) & 0xFFF;
    t->off.vy += 33;
    if (++t->frame >= 30) {
        battle_queue_target_hit(t->actor);
        t->state = -1;
    }
}

/* A flash of 4 frames; nothing starts it. */
void iyashi_flash_task(void)
{
    IyashiTask *t = (IyashiTask *)&D_80162978[D_8015169C];

    iyashi_flash_sprite.u = t->frame * 32 - 128;
    battle_place_scaled(&((IyashiHalo *)t)->pos, 0x1000, -128);
    iyashi_packet = battle_draw_sprite(&iyashi_flash_sprite, D_801517C0->ot, 12, iyashi_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 4)
        t->state = -1;
}

void iyashi_draw_ribbon(IyashiRibbon *s)
{
    SVECTOR v0, v1, v2, v3;
    long p, flag, otz;
    IyashiG4 *pk;
    unsigned int col = 0x3A000000;
    int len, w, j, i;

    if (s->age < 9)
        len = s->age;
    else if (s->age < 13)
        len = 8;
    else if (s->age < 21)
        len = 20 - s->age;
    else
        return;
    if (len < 2)
        return;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    w = len * 20;
    j = (s->head - len) & 7;
    for (i = 1; i < len; i++) {
        v0.vx = v1.vx = s->trail[j].vx;
        v0.vy = s->trail[j].vy - w;
        v1.vy = s->trail[j].vy + w;
        v0.vz = v1.vz = s->trail[j].vz;
        j = (j + 1) & 7;
        w -= 20;
        v2.vx = v3.vx = s->trail[j].vx;
        v2.vy = s->trail[j].vy - w;
        v3.vy = s->trail[j].vy + w;
        v2.vz = v3.vz = s->trail[j].vz;
        pk = iyashi_packet;
        otz = RotAverage4(&v0, &v1, &v2, &v3, &pk->xy0, &pk->xy1, &pk->xy2, &pk->xy3, &p, &flag);
        if (otz > 0) {
            pk->c0 = pk->c1 = col;
            col += 0x101010;
            pk->tag = 0x08000000;
            /* by byte offset: the game stores these before it loads the ordering table, which it doesn't for a
             * struct field */
            *(unsigned int *)((char *)pk + 0x14) = *(unsigned int *)((char *)pk + 0x1C) = col;
            AddPrim(D_801517C0->ot + (otz >> 2), pk);
            iyashi_packet = pk + 1;
        }
    }
}

void iyashi_ribbon_update(IyashiRibbon *s)
{
    MATRIX m;
    SVECTOR unused; /* the game's frame has room for it; nothing touches it */

    if (!D_80062D98) {
        iyashi_ribbon_turn.vy = s->angle;
        RotMatrixYXZ(&iyashi_ribbon_turn, &m);
        ApplyMatrixSV(&m, &s->vel, &s->trail[s->head]);
        s->trail[s->head].vx += iyashi_attacker_place->vx;
        s->trail[s->head].vy += iyashi_attacker_place->vy;
        s->trail[s->head].vz += iyashi_attacker_place->vz;
        s->head = (s->head + 1) & 7;
        s->angle = (s->angle + s->spin) & 0xFFF;
        s->vel.vx -= s->vel.vx >> 2;
        s->vel.vy -= s->vel.vy >> 3;
        if (++s->age >= 20) {
            s->active = 0;
            return;
        }
    }
    iyashi_draw_ribbon(s);
}

/* Runs the ribbons; ends with the last. */
void iyashi_ribbons_task(void)
{
    IyashiTask *t = (IyashiTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 100; i++) {
        if (iyashi_ribbons[i].active) {
            iyashi_ribbon_update(&iyashi_ribbons[i]);
            live++;
        }
    }
    if (!live)
        t->state = -1;
}

IyashiRibbon *iyashi_new_ribbon(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        if (!iyashi_ribbons[i].active) {
            iyashi_ribbons[i].active = 1;
            return &iyashi_ribbons[i];
        }
    }
    return 0;
}

/* The timeline. */
void iyashi_timeline_task(void)
{
    IyashiTask *t = (IyashiTask *)&D_80162978[D_8015169C];
    IyashiTarget *k;
    IyashiRibbon *s;
    int f, i, out, up;
    SVECTOR unused[8]; /* the game's frame has room for it; nothing touches it */

    if (D_80062D98)
        return;
    f = t->frame;
    if (!f)
        battle_sound(0x20, battle_pan_of(&D_801518E4[iyashi_attacker].node.pos), 0x22);
    if (f == 11) {
        battle_task_start(iyashi_halo_task);
        battle_task_start(iyashi_ribbons_task);
    }
    if (f == 52) {
        for (i = 0; i < 10; i++) {
            if ((iyashi_targets >> i) & 1) {
                k = (IyashiTarget *)&D_80162978[battle_task_start(iyashi_target_task)];
                k->actor = i;
                k->off.vx = D_801518E4[i].size;
                k->off.vy = -1000;
                k->off.vz = 0;
                k->angle = rand() & 0xFFF;
                k->spin = 0x200;
            }
        }
    }
    if (f >= 11 && (f -= 11) < 80 && !(f & 3)) {
        s = iyashi_new_ribbon();
        if (s) {
            out = f * 25 + 1000;
            up = f * 6 + 500;
            s->vel.vx = rand() % out + out;
            s->vel.vy = -(rand() % up) - up;
            s->vel.vz = 0;
            s->angle = rand() & 0xFFF;
            s->spin = (rand() & 0x3F) + 0x80;
            s->head = 0;
            s->age = 0;
        }
    }
    if (t->frame == 91)
        t->state = -1;
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void iyashi_flip_task(void)
{
    IyashiTask *t = (IyashiTask *)&D_80162978[D_8015169C];

    iyashi_packet = iyashi_packets[t->frame];
    if (D_80162080 < 2)
        t->state = -1;
    t->frame ^= 1;
}

void iyashi_begin(int targets, int attacker)
{
    int i;

    battle_queue_tim(iyashi_texture, 0, 0, 0);
    battle_task_start(iyashi_flip_task);
    battle_task_start(iyashi_timeline_task);
    iyashi_targets = targets;
    iyashi_attacker = attacker;
    iyashi_attacker_model = &D_801518E4[attacker];
    iyashi_attacker_place = &D_801518E4[attacker].node.pos;
    /* by byte offset: the game's loop keeps no count */
    for (i = 99 * sizeof(IyashiRibbon); i >= 0; i -= sizeof(IyashiRibbon))
        ((IyashiRibbon *)((char *)iyashi_ribbons + i))->active = 0;
}
