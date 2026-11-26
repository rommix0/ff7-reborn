/* MAGIC/DOKUFUKI.BIN, a poison spit with two entries: 0x801B0000-0x801B0A20, then its texture and sprites. Dokueki's
 * spit (the same stream and splashes), from the attacker's bone the entry picks (the second sets bone 8), drawn
 * additive, with effect 0x6B on the attacker and sound 0xB2 as it starts. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} DokufukiFlip;

/* The spit's pieces: a drop of the stream (v its speed, kind its sprite frame), the stream from the mouth (ry which way
 * it heads, n how far a drop goes a frame), a splash on the target (kind which of the flipbooks). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short ry, pad16;
    short n; /* a drop's is handed to battle_place_scaled, which ignores it */
    short kind;
} DokufukiPiece;

/* The spit at one target: from the attacker's bone to the target. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} DokufukiMain;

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
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char dokufuki_tim[]; /* the texture (a TIM) */
extern int dokufuki_drop_frames; /* the drop's frame count */
extern short dokufuki_bone; /* the attacker's bone the spit comes from */
extern BattleSpriteSet dokufuki_splash_sprites; /* the splashes */
extern unsigned char *dokufuki_splash_flipbooks[]; /* the splashes' flipbooks */
extern BattleSpriteSet dokufuki_drop_sprites; /* the drop */
extern unsigned char dokufuki_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *dokufuki_packet; /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dokufuki_flip_task(void)
{
    DokufukiFlip *t = (DokufukiFlip *)&D_80162978[D_8015169C];

    dokufuki_packet = (POLY_FT4 *)dokufuki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash plays its flipbook once, larger for kinds other than 0 and darker for kind 4; kind 0 drawn additive. */
void dokufuki_splash_task(void);

#ifdef NON_MATCHING
/* Register use: the game keeps the sprite set's address in $a0 and $s1 (a dead copy) where this C reloads it (a set
 * pointer and a handful of forms tried). */
void dokufuki_splash_task(void)
{
    DokufukiPiece *t = (DokufukiPiece *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, !t->kind ? 0x2000 : 0x3000, 0);
    unsigned char c;

    dokufuki_splash_sprites.frame = t->frame;
    c = t->kind == 4 ? 0x40 : 0x60;
    dokufuki_splash_sprites.r = dokufuki_splash_sprites.g = dokufuki_splash_sprites.b = c;
    dokufuki_splash_sprites.data = dokufuki_splash_flipbooks[t->kind];
    /* the game hands the mode the OT entry's link, not the entry's address */
    if (!t->kind && m->t[2] > 0)
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
    dokufuki_packet = battle_draw_sprite_set(&dokufuki_splash_sprites, D_801517C0->ot, 12, dokufuki_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)dokufuki_splash_flipbooks[t->kind])[1])
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/dokufuki/nonmatchings/dokufuki", dokufuki_splash_task);
#endif

/* A drop flies on at its speed, a sprite frame every 2 frames, until its flipbook is done; drawn additive. */
void dokufuki_drop_task(void);

#ifdef NON_MATCHING
/* As dokueki's drop: two stack stores of the call swap. */
void dokufuki_drop_task(void)
{
    DokufukiPiece *t = (DokufukiPiece *)&D_80162978[D_8015169C];
    int unset; /* the game passes whatever $a3 holds */
    MATRIX *m;

    m = VIEW_ARGS(battle_place_scaled, MATRIX * (*)(SVECTOR *, int, int, int, int, int, int))
    (&t->pos, 0x1800, 0, unset, t->n, 0x4000, 0x4000);
    dokufuki_drop_sprites.frame = t->kind;
    if (m->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        dokufuki_packet = battle_draw_sprite_set(&dokufuki_drop_sprites, D_801517C0->ot, 12, dokufuki_packet);
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->frame++;
    if (t->frame >> 1 == dokufuki_drop_frames)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/dokufuki/nonmatchings/dokufuki", dokufuki_drop_task);
#endif

/* A drop a frame for 32 frames, tipped up and swung side to side on a sine. */
void dokufuki_stream_task(void)
{
    DokufukiPiece *t = (DokufukiPiece *)&D_80162978[D_8015169C];
    DokufukiPiece *c;
    SVECTOR rot, ahead;
    MATRIX m;

    if (D_80062D98)
        return;
    c = (DokufukiPiece *)&D_80162978[battle_task_start(dokufuki_drop_task)];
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
void dokufuki_spit_task(void)
{
    DokufukiMain *t = (DokufukiMain *)&D_80162978[D_8015169C];
    DokufukiPiece *c;
    SVECTOR unused, d;
    MATRIX unused2;
    int a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (DokufukiPiece *)&D_80162978[battle_task_start(dokufuki_stream_task)];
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
        c = (DokufukiPiece *)&D_80162978[battle_task_start(dokufuki_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &c->pos);
        c->pos.vx += rcos((short)a) * 800 >> 12;
        c->pos.vy += rsin((short)a) * 800 >> 12;
        c->kind = 1;
        c = (DokufukiPiece *)&D_80162978[battle_task_start(dokufuki_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &c->pos);
        c->pos.vx += rand() % 600 - 300;
        c->pos.vy += rand() % 600 - 300;
        c->pos.vz += rand() % 600 - 300;
        c->kind = 0;
    }
    if (++t->frame == 60)
        t->state = -1;
}


void dokufuki_target(int target, int attacker)
{
    DokufukiMain *t = (DokufukiMain *)&D_80162978[battle_task_start(dokufuki_spit_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[dokufuki_bone], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void dokufuki_start(int targets, int attacker)
{
    battle_task_start(dokufuki_flip_task);
    battle_queue_tim(dokufuki_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, dokufuki_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x6B, attacker, 0);
    snd_request.id = 0x28;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = 0xB2;
    snd_submit_request();
}

/* The spit from the attacker's bone 8. */
void dokufuki_start_bone8(int targets, int attacker)
{
    dokufuki_bone = 8;
    battle_task_start(dokufuki_flip_task);
    battle_queue_tim(dokufuki_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, dokufuki_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x6B, attacker, 0);
    snd_request.id = 0x28;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = 0xB2;
    snd_submit_request();
}
