/* MAGIC/DOKUEKI.BIN, a poison spit: 0x801B0000-0x801B08DC, then its texture and sprites. For each target, 4 frames
 * apart: the attacker spits a stream of drops from its mouth toward the target for 32 frames, wavering side to side;
 * from frame 41 to 47 two splashes a frame on the target (one swinging round it, one at random), the hit and sound 0x95
 * at 50. Sound 0xB2 as it starts. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* The flip task: frame is the buffer. */
typedef struct {
    short state, frame;
} DokuekiFlip;

/* The spit's pieces: a drop of the stream (v its speed, kind its sprite frame), the stream from the mouth (ry which way
 * it heads, n how far a drop goes a frame), a splash on the target (kind which of the flipbooks). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short ry, pad16;
    short n; /* a drop's is handed to battle_place_scaled, which ignores it */
    short kind;
} DokuekiPiece;

/* The spit at one target: from the attacker's mouth to the target. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} DokuekiMain;

int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
void RotMatrixY(int a, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char dokueki_tim[]; /* the texture (a TIM) */
extern int dokueki_drop_frames; /* the drop's frame count */
extern BattleSpriteSet dokueki_splash_sprites; /* the splashes */
extern unsigned char *dokueki_splash_flipbooks[]; /* the splashes' flipbooks */
extern BattleSpriteSet dokueki_drop_sprites; /* the drop */
extern unsigned char dokueki_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *dokueki_packet; /* the next free packet */

void dokueki_begin(int targets, int attacker);

void dokueki_start(int targets, int attacker)
{
    dokueki_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dokueki_flip_task(void)
{
    DokuekiFlip *t = (DokuekiFlip *)&D_80162978[D_8015169C];

    dokueki_packet = (POLY_FT4 *)dokueki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash plays its flipbook once; kind 4 is drawn darker. */
void dokueki_splash_task(void)
{
    DokuekiPiece *t = (DokuekiPiece *)&D_80162978[D_8015169C];
    unsigned char c;

    battle_place_scaled(&t->pos, 0x2000, 0);
    dokueki_splash_sprites.frame = t->frame;
    c = t->kind == 4 ? 0x40 : 0x60;
    dokueki_splash_sprites.r = dokueki_splash_sprites.g = dokueki_splash_sprites.b = c;
    dokueki_splash_sprites.data = dokueki_splash_flipbooks[t->kind];
    dokueki_packet = battle_draw_sprite_set(&dokueki_splash_sprites, D_801517C0->ot, 12, dokueki_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)dokueki_splash_flipbooks[t->kind])[1])
        t->state = -1;
}

/* A drop flies on at its speed, a sprite frame every 2 frames, until its flipbook is done. */
void dokueki_drop_task(void);

#ifdef NON_MATCHING
/* Two stack stores swap: the game stores the call's last 0x4000 before the one ahead of it, and loads kind before the
 * draw's other arguments (its argument list tried as int, short, variadic and unprototyped). */
void dokueki_drop_task(void)
{
    DokuekiPiece *t = (DokuekiPiece *)&D_80162978[D_8015169C];
    int unset; /* the game passes whatever $a3 holds */

    VIEW_ARGS(battle_place_scaled, MATRIX * (*)(SVECTOR *, int, int, int, int, int, int))
    (&t->pos, 0x1800, 0, unset, t->n, 0x4000, 0x4000);
    dokueki_drop_sprites.frame = t->kind;
    dokueki_packet = battle_draw_sprite_set(&dokueki_drop_sprites, D_801517C0->ot, 12, dokueki_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->frame++;
    if (t->frame >> 1 == dokueki_drop_frames)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/dokueki/nonmatchings/dokueki", dokueki_drop_task);
#endif

/* A drop a frame for 32 frames, tipped up and swung side to side on a sine. */
void dokueki_stream_task(void)
{
    DokuekiPiece *t = (DokuekiPiece *)&D_80162978[D_8015169C];
    DokuekiPiece *c;
    SVECTOR rot, ahead;
    MATRIX m;

    if (D_80062D98)
        return;
    c = (DokuekiPiece *)&D_80162978[battle_task_start(dokueki_drop_task)];
    c->pos.vx = t->pos.vx;
    c->pos.vy = t->pos.vy;
    c->pos.vz = t->pos.vz;
    c->kind = t->frame >> 1;
    ahead.vx = 0;
    ahead.vy = 0;
    ahead.vz = t->n;
    rot.vx = 0;
    rot.vy = -rsin(t->frame * 136) / 16;
    rot.vz = 0x200;
    RotMatrixZYX(&rot, &m);
    RotMatrixY(t->ry, &m);
    ApplyMatrixSV(&m, &ahead, &c->v);
    if (++t->frame == 32)
        t->state = -1;
}

/* The spit's frames: the stream at 0, the splashes 41-47, the hit at 50; done at 60. */
void dokueki_spit_task(void)
{
    DokuekiMain *t = (DokuekiMain *)&D_80162978[D_8015169C];
    DokuekiPiece *c;
    SVECTOR unused, d;
    MATRIX unused2;
    int a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (DokuekiPiece *)&D_80162978[battle_task_start(dokueki_stream_task)];
        c->ry = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        c->pos.vx = t->from.vx;
        c->pos.vy = t->from.vy;
        c->pos.vz = t->from.vz;
        d.vx = t->to.vx - c->pos.vx;
        d.vz = t->to.vz - c->pos.vz;
        c->n = SquareRoot0(d.vx * d.vx + d.vz * d.vz) / 24;
    }
    if (t->frame == 50) {
        battle_queue_target_hit(t->target);
        snd_request.id = 0x29;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x95;
        snd_submit_request();
    }
    if (t->frame >= 41 && t->frame < 48) {
        a = t->frame * 512 - 0x5400;
        c = (DokuekiPiece *)&D_80162978[battle_task_start(dokueki_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &c->pos);
        c->pos.vx += rcos((short)a) * 800 >> 12;
        c->pos.vy += rsin((short)a) * 800 >> 12;
        c->kind = 1;
        c = (DokuekiPiece *)&D_80162978[battle_task_start(dokueki_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &c->pos);
        c->pos.vx += rand() % 600 - 300;
        c->pos.vy += rand() % 600 - 300;
        c->pos.vz += rand() % 600 - 300;
        c->kind = 0;
    }
    if (++t->frame == 60)
        t->state = -1;
}

void dokueki_target(int target, int attacker)
{
    DokuekiMain *t = (DokuekiMain *)&D_80162978[battle_task_start(dokueki_spit_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void dokueki_begin(int targets, int attacker)
{
    battle_queue_tim(dokueki_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, dokueki_target);
    snd_request.id = 0x28;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = 0xB2;
    snd_submit_request();
    battle_task_start(dokueki_flip_task);
}
