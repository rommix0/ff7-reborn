/* MAGIC/MIZU.BIN: 0x801B0000-0x801B0B54, then its model, sprites and texture. From the attacker's bone 8 a jet of
 * water (a model stretched over the distance) shoots at each target, 4 frames apart; over frames 6-9 three splashes
 * and 10 droplets a frame burst at the target; its hit is at frame 10. Sound 0xEB at the attacker. GCC
 * 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char rgbc[4];
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
int ratan2(int y, int x);
int SquareRoot0(int a);

/* A target's task: the jet from the attacker's bone 8 to the target's bone 0, 20 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} MizuShot;

/* The jet at pos along dir, stretched to length. */
typedef struct {
    short state, frame;
    SVECTOR pos, dir;
    short angle, pad16;
    short length;
} MizuJet;

/* A splash: big ones (1) and small (0) play different sprites. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[7];
    short big;
} MizuSplash;

/* A drop flying from pos by vel, slowing by a quarter a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
} MizuDrop;

typedef union {
    MizuJet jet;
    MizuSplash splash;
    MizuDrop drop;
} MizuTask;

extern unsigned char mizu_texture[]; /* the texture */
extern BattleSpriteSet mizu_splash; /* the splash */
extern unsigned char *mizu_splash_files[2]; /* the splashes' sprite files: the frame count at +4 */
extern BattleDraw mizu_jet_draw; /* the jet */
extern VECTOR mizu_jet_scale; /* the jet's scale */
extern SVECTOR mizu_jet_rot; /* the jet's turn */
extern short mizu_jet_reach; /* how far the jet reaches, in quarters: it grows over 4 frames */
extern unsigned char mizu_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *mizu_packet; /* the next free packet */

void mizu_begin(int targets, int attacker);

void mizu_start(int targets, int attacker)
{
    mizu_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void mizu_flip_task(void)
{
    MizuShot *t = (MizuShot *)&D_80162978[D_8015169C];

    mizu_packet = mizu_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void mizu_splash_task(void)
{
    MizuSplash *t = (MizuSplash *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, !t->big ? 0x1800 : 0x2000, 0);
    mizu_splash.frame = t->frame;
    mizu_splash.rgbc[0] = mizu_splash.rgbc[1] = mizu_splash.rgbc[2] = 0x60;
    mizu_splash.data = mizu_splash_files[t->big];
    mizu_packet = battle_draw_sprite_set(&mizu_splash, D_801517C0->ot, 12, mizu_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)mizu_splash_files[t->big])[1])
        t->state = -1;
}

void mizu_drop_task(void)
{
    MizuDrop *t = (MizuDrop *)&D_80162978[D_8015169C];
    TILE_1 *tile;
    long z, p, flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    tile = mizu_packet;
    SetTile1(tile);
    tile->code = 0x6A;
    z = RotTransPers(&t->pos, (long *)&tile->x0, &p, &flag);
    if (z > 0) {
        tile->r0 = tile->g0 = tile->b0 = 0x80;
        AddPrim(&D_801517C0->ot[z >> 2], tile);
        mizu_packet = tile + 1;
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

void mizu_jet_task(void)
{
    MizuJet *t = (MizuJet *)&D_80162978[D_8015169C];
    MATRIX m, look, cm;

    battle_look_matrix(&t->dir, &look);
    RotMatrix(&mizu_jet_rot, &m);
    MulMatrix0(&look, &m, &m);
    mizu_jet_scale.vy = t->length * mizu_jet_reach / 4;
    ScaleMatrix(&m, &mizu_jet_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    mizu_packet = battle_draw_part(&mizu_jet_draw, D_801517C0->ot, 12, mizu_packet);
    if (D_80062D98)
        return;
    if (t->frame < 4) {
        mizu_jet_reach++;
    } else {
        mizu_jet_scale.vx -= 0x800;
        mizu_jet_scale.vz -= 0x800;
    }
    if (++t->frame == 8)
        t->state = -1;
}

void mizu_target_task(void)
{
    MizuShot *t = (MizuShot *)&D_80162978[D_8015169C];
    MizuTask *n;
    SVECTOR rot, v, dir;
    MATRIX m;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (MizuTask *)&D_80162978[battle_task_start(mizu_jet_task)];
        n->jet.angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n->jet.pos.vx = t->from.vx;
        n->jet.pos.vy = t->from.vy;
        n->jet.pos.vz = t->from.vz;
        dir.vx = n->jet.dir.vx = t->to.vx - t->from.vx;
        dir.vy = n->jet.dir.vy = t->to.vy - t->from.vy;
        dir.vz = n->jet.dir.vz = t->to.vz - t->from.vz;
        n->jet.length = (short)SquareRoot0(dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz) * 4096 / 2800;
    }
    if (t->frame == 10)
        battle_queue_target_hit(t->target);
    if (t->frame >= 6 && t->frame <= 9) {
        for (i = 0; i < 2; i++) {
            n = (MizuTask *)&D_80162978[battle_task_start(mizu_splash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->splash.pos);
            n->splash.pos.vx += rand() % 1200 - 600;
            n->splash.pos.vy += rand() % 1200 - 600;
            n->splash.pos.vz += rand() % 1200 - 600;
            n->splash.big = 0;
        }
        n = (MizuTask *)&D_80162978[battle_task_start(mizu_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->splash.pos);
        n->splash.pos.vx += rand() % 600 - 300;
        n->splash.pos.vy += rand() % 600 - 300;
        n->splash.pos.vz += rand() % 600 - 300;
        n->splash.big = 1;
        for (i = 0; i < 10; i++) {
            n = (MizuTask *)&D_80162978[battle_task_start(mizu_drop_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->drop.pos);
            v.vy = v.vx = 0;
            v.vz = rand() % 100 + 250;
            rot.vx = rand();
            rot.vy = rand();
            rot.vz = 0;
            RotMatrix(&rot, &m);
            ApplyMatrixSV(&m, &v, &n->drop.vel);
        }
    }
    if (++t->frame == 20)
        t->state = -1;
}

void mizu_target(int target, int attacker)
{
    MizuShot *t = (MizuShot *)&D_80162978[battle_task_start(mizu_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void mizu_begin(int targets, int attacker)
{
    battle_task_start(mizu_flip_task);
    battle_queue_tim(mizu_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, mizu_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xEB, attacker, 0);
}
