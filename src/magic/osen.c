/* MAGIC/OSEN.BIN: 0x801B0000-0x801B10DC, then its texture, sprites and model, and past the file its packet buffers.
 * For 12 frames rings of rippling water fly from the attacker toward the targets' middle; at 30 a steaming model
 * rises over the whole view while a sprite on the view's centre glows; from 31 to 39 splashes (and a battle task's
 * sprite each) burst round each target; the hit at 80. Sound 0xBA at the attacker. Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;    /* the run's: the targets' middle; the glow's: its turn */
    short pad14[3];
    short phase;    /* a ring's: its ripple's */
    short pad1C[2];
} OsenTask;
#define TASK(i) ((OsenTask *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_add_draw_mode(void *ot, unsigned short tpage);
int battle_task60_start(void (*fn)(void));
extern short D_801590D4; /* the battle task running */
int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
unsigned short GetTPage(int tp, int abr, int x, int y);
unsigned short GetClut(int x, int y);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(long x, long y);

extern unsigned char osen_texture[]; /* the texture */
extern int osen_splash_frames; /* the splash's frame count, in its sprite file */
extern int osen_spray_frames; /* the spray's frame count */
extern int osen_ring_frames; /* the ring's sprite's frame count */
extern BattleSpriteSet osen_splash; /* the splash */
extern BattleSpriteSet osen_spray; /* the spray */
extern BattleSpriteSet osen_glow; /* the glow */
extern short osen_glow_level; /* its level */
extern BattleSpriteSet osen_ring_sprite; /* a ring's sprite */
extern short osen_steam_shade; /* the steam's shade, /16 */
extern VECTOR osen_steam_scale; /* its scale */
extern BattleDraw osen_steam_draw; /* the steam */
extern MATRIX osen_matrix; /* osen_place_turned's */
extern unsigned char osen_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *osen_packet; /* the next free packet */
extern int osen_targets; /* the targets */

void osen_begin(int targets, int attacker);

void osen_start(int targets, int attacker)
{
    osen_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void osen_flip_task(void)
{
    OsenTask *t = TASK(D_8015169C);

    osen_packet = osen_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash by a target, additive; its flipbook once through. */
void osen_splash_task(void)
{
    OsenTask *t = TASK(D_8015169C);
    MATRIX *m = battle_place_scaled(&t->pos, 0x2000, 0);

    /* the game hands the mode the OT entry's link, not the entry's address */
    if (m->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        osen_splash.frame = t->frame;
        osen_packet = battle_draw_sprite_set(&osen_splash, D_801517C0->ot, 12, osen_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == osen_splash_frames)
        t->state = -1;
}

/* A spray by a target, a battle task (D_801621F0) drawing into BATTLE.X's packets; its flipbook once through. */
void osen_spray_task(void)
{
    OsenTask *t = (OsenTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x1000, 0);
    osen_spray.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&osen_spray, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == osen_spray_frames)
        t->state = -1;
}

MATRIX *osen_place_turned(SVECTOR *pos, SVECTOR *rot, short scale)
{
    VECTOR s;

    RotMatrixYXZ(rot, &osen_matrix);
    s.vx = s.vy = s.vz = scale;
    ScaleMatrix(&osen_matrix, &s);
    osen_matrix.t[0] = pos->vx;
    osen_matrix.t[1] = pos->vy;
    osen_matrix.t[2] = pos->vz;
    SetRotMatrix(&osen_matrix);
    SetTransMatrix(&osen_matrix);
    return &osen_matrix;
}

/* The glow: a sprite turning on the view's centre, brightening for 16 frames and dimming from 45; 60 frames. */
void osen_glow_task(void)
{
    OsenTask *t = TASK(D_8015169C);

    osen_place_turned(&t->pos, &t->vel, 0x1000);
    osen_glow.r = osen_glow.g = osen_glow.b = osen_glow_level * 6;
    osen_packet = battle_draw_sprite_set(&osen_glow, D_801517C0->ot, 12, osen_packet);
    if (D_80062D98)
        return;
    t->vel.vz += 16;
    if (t->frame < 16)
        osen_glow_level++;
    if (t->frame >= 45)
        osen_glow_level--;
    if (++t->frame == 60)
        t->state = -1;
}

/* A ripple: a strip of 8 quads 126 across, its sides waving by amp along phase (AWA.BIN's ripple, smaller). */
void osen_draw_ripple(short amp, short phase, short step, short grey)
{
    SVECTOR v[4];
    long z, pz, flag;
    POLY_FT4 *p;
    unsigned short clut, tpage;
    int rgbc;
    int a, b, y0, y1;
    short i;

    rgbc = 0x2E000000 | grey << 16 | grey << 8 | grey;
    tpage = GetTPage(0, 2, 0x380, 0);
    clut = GetClut(0x80, 0x1E3);
    p = osen_packet;
    for (i = 0; i < 8; i++) {
        a = rsin(phase + i * step) * amp >> 12;
        b = rsin(phase + (i + 1) * step) * amp >> 12;
        y0 = i * 127;
        v[0].vx = a - 63;
        v[1].vx = a + 63;
        v[2].vx = b - 63;
        v[3].vx = b + 63;
        v[0].vy = v[1].vy = y0 / 8 - 63;
        y1 = (i + 1) * 127;
        v[2].vy = v[3].vy = y1 / 8 - 63;
        v[0].vx <<= 3;
        v[1].vx <<= 3;
        v[2].vx <<= 3;
        v[3].vx <<= 3;
        v[0].vy <<= 3;
        v[1].vy <<= 3;
        v[2].vy <<= 3;
        v[3].vy <<= 3;
        v[0].vz = v[1].vz = v[2].vz = v[3].vz = 0;
        z = RotTransPers4(&v[0], &v[1], &v[2], &v[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2,
                          (long *)&p->x3, &pz, &flag);
        if (z <= 0)
            continue;
        p->tag = 0x09000000;
        *(int *)&p->r0 = rgbc;
        p->u0 = p->u2 = 0x80;
        p->u1 = p->u3 = 0xFF;
        p->v0 = p->v1 = y0 / 8;
        p->v2 = p->v3 = y1 / 8;
        p->tpage = tpage;
        p->clut = clut;
        addPrim(&D_801517C0->ot[z >> 2], p);
        p++;
    }
    osen_packet = p;
}

/* A ring flying to the targets: its ripple (additive) and a sprite, fading from frame 27; 35 frames. */
void osen_ring_task(void)
{
    OsenTask *t = TASK(D_8015169C);
    MATRIX *m;
    short fade;

    fade = 8;
    if (t->frame >= 27)
        fade = 35 - t->frame;
    m = battle_place_scaled(&t->pos, 0x1800, 0);
    if (m->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        osen_draw_ripple(8, t->phase, 800, fade * 4);
    }
    battle_place_scaled(&t->pos, 0x1800, 0);
    osen_ring_sprite.frame = t->frame % osen_ring_frames;
    osen_ring_sprite.r = osen_ring_sprite.g = osen_ring_sprite.b = fade * 12;
    osen_packet = battle_draw_sprite_set(&osen_ring_sprite, D_801517C0->ot, 12, osen_packet);
    t->phase += 0x100;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 35)
        t->state = -1;
}

/* The steam: a model filling the view from (160, 100), turning and stretching up; 50 frames. */
void osen_steam_task(void)
{
    OsenTask *t = TASK(D_8015169C);
    MATRIX m, unused;
    SVECTOR rot;
    long ox, oy;

    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(160, 100);
    osen_steam_scale.vy = t->frame * 300 + 0x2000;
    rot.vx = 0x400;
    rot.vy = t->frame << 4;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ScaleMatrix(&m, &osen_steam_scale);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 8000;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    osen_steam_draw.shade = osen_steam_shade << 4;
    osen_packet = battle_draw_part(&osen_steam_draw, D_801517C0->ot, 12, osen_packet);
    SetGeomOffset(ox, oy);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        osen_steam_shade++;
    if (t->frame >= 43)
        osen_steam_shade--;
    if (++t->frame == 50)
        t->state = -1;
}

/* The run: a ring each frame for 12, the glow and steam at 30, splashes 31 to 39, the hit at 80; 100 frames. */
void osen_main_task(void)
{
    OsenTask *t = TASK(D_8015169C);
    OsenTask *n;
    SVECTOR v, rot;
    MATRIX m;
    long flag;
    short a, i;

    if (D_80062D98)
        return;
    if (t->frame < 12) {
        n = TASK(battle_task_start(osen_ring_task));
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        a = rand() & 0xFFF;
        v.vx = (unsigned int)(rcos(a) * 5) >> 8; /* the short keeps the same bits as >> */
        v.vy = (unsigned int)(rsin(a) * 5) >> 8;
        v.vz = 0;
        rot.vx = rot.vz = 0;
        rot.vy = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        RotMatrixYXZ(&rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        n->vel.vx = (t->vel.vx - t->pos.vx) / 30 + v.vx;
        n->vel.vy = (t->vel.vy - t->pos.vy) / 30 + v.vy;
        n->vel.vz = (t->vel.vz - t->pos.vz) / 30 + v.vz;
        n->phase = 50;
    }
    if (t->frame >= 31 && t->frame <= 39) {
        for (i = 0; i < 10; i++) {
            if (osen_targets >> i & 1) {
                n = TASK(battle_task_start(osen_splash_task));
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 800 - 400;
                n->pos.vy += rand() % 800 - 400;
                n->pos.vz += rand() % 800 - 400;
                n = (OsenTask *)&D_801621F0[battle_task60_start(osen_spray_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 1200 - 600;
                n->pos.vy += rand() % 1200 - 600;
                n->pos.vz += rand() % 1200 - 600;
            }
        }
    }
    if (t->frame == 30) {
        n = TASK(battle_task_start(osen_glow_task));
        n->pos.vx = 0;
        n->pos.vy = 0;
        n->pos.vz = 2000;
        n->vel.vx = n->vel.vy = n->vel.vz = 0;
        if (t->frame == 30)
            battle_task_start(osen_steam_task);
    }
    if (t->frame == 80) {
        for (i = 0; i < 10; i++) {
            if (osen_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 100)
        t->state = -1;
}

void osen_begin(int targets, int attacker)
{
    OsenTask *t;

    battle_task_start(osen_flip_task);
    osen_targets = targets;
    battle_queue_tim(osen_texture, 0, 0, 0);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xBA, attacker, 0);
    t = TASK(battle_task_start(osen_main_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->vel);
}
