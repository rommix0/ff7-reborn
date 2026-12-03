/* MAGIC/WLASER.BIN: 0x801B0000-0x801B08B8, then its texture, sprites and the packet buffers. A laser: for each target
 * two beams from the attacker's bones 6 and 7 to the target, dust rising there from frame 4 to 15, the hit and sound
 * 0xFA at frame 10. Sound 0x3A at the start. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} WlaserFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    WlaserFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} WlaserSprites;

/* A task's record. A beam: pos the attacker's bone, to the target's. A dust sprite: pos, kind its flipbook. A
 * target's: to the target's bone, 35 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;
    short pad14, kind;
    short pad18[2];
    short target, attacker;
} WlaserTask;

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char wlaser_tim[]; /* the texture (a TIM) */
extern WlaserFlipbook wlaser_beam_book; /* the beam's flipbook */
extern WlaserSprites wlaser_dust; /* dust */
extern WlaserFlipbook *wlaser_dust_books[3]; /* dust's three flipbooks */
extern WlaserSprites wlaser_beam; /* the beam */
extern SVECTOR wlaser_beam_rot; /* the beam's turn */
extern unsigned char wlaser_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *wlaser_packet; /* the next free packet */

int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int SquareRoot0(int a);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(WlaserSprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

void wlaser_begin(int targets, int attacker);

void wlaser_start(int targets, int attacker)
{
    wlaser_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wlaser_flip_task(void)
{
    WlaserTask *t = (WlaserTask *)&D_80162978[D_8015169C];

    wlaser_packet = (unsigned int *)wlaser_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void wlaser_dust_task(void)
{
    WlaserTask *s = (WlaserTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, 0x2000, 0);
    wlaser_dust.book = wlaser_dust_books[s->kind];
    wlaser_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&wlaser_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == wlaser_dust_books[s->kind]->frames)
        s->state = -1;
}

/* A beam: the sprite stretched from the attacker's bone to the target. */
void wlaser_beam_task(void)
{
    WlaserTask *t = (WlaserTask *)&D_80162978[D_8015169C];
    MATRIX look, m, world;
    SVECTOR d;
    VECTOR scale;
    short len;
    int frames;

    d.vx = t->to.vx - t->pos.vx;
    d.vy = t->to.vy - t->pos.vy;
    d.vz = t->to.vz - t->pos.vz;
    len = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
    battle_look_matrix(&d, &look);
    RotMatrix(&wlaser_beam_rot, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = (len << 12) / 2000;
    scale.vy = scale.vz = 0x4000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    wlaser_beam.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&wlaser_beam, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    frames = wlaser_beam_book.frames;
    if (++t->frame == frames)
        t->state = -1;
}

/* A target's: the two beams at once, dust from frame 4 (one a frame to 7, then two to 15), the hit at 10. */
void wlaser_target_task(void)
{
    WlaserTask *t = (WlaserTask *)&D_80162978[D_8015169C];
    WlaserTask *s;
    MATRIX unused1;
    VECTOR unused2;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        for (i = 6; i < 8; i++) {
            s = (WlaserTask *)&D_80162978[battle_task_start(wlaser_beam_task)];
            battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[i], &s->pos);
            s->to.vx = t->to.vx;
            s->to.vy = t->to.vy;
            s->to.vz = t->to.vz;
        }
    }
    if (t->frame >= 4 && t->frame < 8) {
        s = (WlaserTask *)&D_801621F0[battle_task60_start(wlaser_dust_task)];
        s->pos.vx = t->to.vx + rand() % 800 - 400;
        s->pos.vy = t->to.vy + rand() % 800 - 400;
        s->pos.vz = t->to.vz + rand() % 800 - 400;
        s->kind = 0;
    }
    if (t->frame >= 8 && t->frame < 16) {
        s = (WlaserTask *)&D_801621F0[battle_task60_start(wlaser_dust_task)];
        s->pos.vx = t->to.vx + rand() % 1200 - 600;
        s->pos.vy = t->to.vy + rand() % 1200 - 600;
        s->pos.vz = t->to.vz + rand() % 1200 - 600;
        s->kind = 1;
        s = (WlaserTask *)&D_801621F0[battle_task60_start(wlaser_dust_task)];
        s->pos.vx = t->to.vx + rand() % 1200 - 600;
        s->pos.vy = t->to.vy + rand() % 1200 - 600;
        s->pos.vz = t->to.vz + rand() % 1200 - 600;
        s->kind = 2;
    }
    if (t->frame == 10) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0xFA, t->target, 0);
    }
    if (++t->frame == 35)
        t->state = -1;
}

void wlaser_target(int target, int attacker)
{
    WlaserTask *t = (WlaserTask *)&D_80162978[battle_task_start(wlaser_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    t->attacker = attacker;
}

void wlaser_begin(int targets, int attacker)
{
    battle_task_start(wlaser_flip_task);
    battle_queue_tim(wlaser_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, wlaser_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x3A, attacker, 0);
}
