/* MAGIC/SEARCH.BIN: 0x801B0000-0x801B0020 read-only data (a local initialiser), its code to 0x801B0954, then its
 * texture, two beam models, the spark flipbook and draw records, and the two packet buffers. The stage fades to black
 * and on each target (4 frames apart) four beams sweep from the attacker's bone 9 to the target's hit bone, swaying,
 * fading in over 8 frames and out from 25; two of them shed sparks at the target. The target is hit on 16 and the
 * stage fades back on 40. Effect 0x62 plays at the attacker. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* Every task here: a target's (pos the attacker's bone 9, to the target's hit bone), a beam (from pos, length the
 * distance, which of the four), a spark at pos. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to; /* a beam's: to.vy its heading */
    short length; /* a beam's: its y scale */
    short beam; /* odd: wide, drawn bright, no sparks; 0-1 sway one way, 2-3 the other */
    short target;
    short pad1A;
    short dist; /* a beam's: from the attacker to the target */
} SearchTask;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */

SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int rsin(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);

extern unsigned char search_tim[];     /* the texture */
extern unsigned char search_wide_model[], search_narrow_model[]; /* the beams: wide, narrow */
extern BattleFlipbook search_spark_book;      /* the sparks */
extern BattleSpriteSet search_sparks;     /* the sparks */
extern short search_fade;               /* the beams' fade, 0-8 */
extern BattleDraw search_beam_draw;          /* the beams */
extern SVECTOR search_dist;             /* the last target's distance */
extern MATRIX search_look;              /* turned toward the last target */
extern unsigned char search_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *search_packet;               /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void search_flip_task(void)
{
    SearchTask *t = (SearchTask *)&D_80162978[D_8015169C];

    search_packet = search_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Puts the camera's turn, scaled, then rot under it: nothing calls it. */
void search_place_unused(SVECTOR *pos, SVECTOR *rot, short scale)
{
    MATRIX m;
    MATRIX s = { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0, 0, 0 } };
    VECTOR unused;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s.m[0][0] = s.m[1][1] = s.m[2][2] = scale;
    MulMatrix(&s, &D_800FA63C.m);
    RotMatrixYXZ(rot, &m);
    MulMatrix(&s, &m);
    SetRotMatrix(&s);
    SetTransMatrix(&s);
}

/* A spark at pos through its flipbook. */
void search_spark_task(void)
{
    SearchTask *t = (SearchTask *)&D_80162978[D_8015169C];
    int frames;

    battle_place_scaled(&t->pos, 0x1800, 0);
    search_sparks.frame = t->frame;
    search_packet = battle_draw_sprite_set(&search_sparks, D_801517C0->ot, 12, search_packet);
    if (D_80062D98)
        return;
    frames = search_spark_book.frames;
    if (++t->frame >= frames)
        t->state = -1;
}

/* A beam swaying out from pos toward the target, 32 frames; the narrow ones shed a spark at its end each frame. An int
 * that falls off its end: the game's keeps v0 live to the return. */
int search_beam_task(void)
{
    SearchTask *t = (SearchTask *)&D_80162978[D_8015169C];
    SearchTask *p;
    MATRIX m, unused;
    SVECTOR rot, sway, end;
    VECTOR scale;
    long flag;
    short side;
    int a;

    side = (t->beam >> 1) * 2 - 1;
    sway.vx = rot.vx = rsin(t->frame << 8) / 40 * side;
    a = rsin(t->frame << 7) >> 5;
    rot.vz = 0;
    sway.vz = 0;
    rot.vx -= 0x400;
    sway.vy = rot.vy = a * side;
    RotMatrixYXZ(&rot, &m);
    MulMatrix0(&search_look, &m, &m);
    scale.vy = t->length;
    scale.vx = scale.vz = !(t->beam & 1) ? 0x1400 : 0x1E00;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    search_beam_draw.model = !(t->beam & 1) ? search_narrow_model : search_wide_model;
    search_beam_draw.shade = !(t->beam & 1) ? 0x1000 - search_fade * 32 : 0x1000 - search_fade * 24;
    search_packet = battle_draw_part(&search_beam_draw, D_801517C0->ot, 12, search_packet);
    if (!D_80062D98) {
        if (!(t->beam & 1)) {
            p = (SearchTask *)&D_80162978[battle_task_start(search_spark_task)];
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
            end.vx = 0;
            end.vy = 0;
            end.vz = t->dist;
            RotMatrixYXZ(&sway, &m);
            MulMatrix0(&search_look, &m, &m);
            m.t[0] = p->pos.vx;
            m.t[1] = p->pos.vy;
            m.t[2] = p->pos.vz;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&end, &p->pos, &flag);
            p->to.vx = 0;
            p->to.vy = t->to.vy;
            p->to.vz = 0;
        }
        if (t->frame < 8)
            search_fade++;
        if (t->frame >= 25)
            search_fade--;
        if (++t->frame == 32)
            t->state = -1;
    }
}

/* A target's clock, 40 frames: the four beams, the hit on 16, the stage faded back at the end. */
void search_target_task(void)
{
    SearchTask *t = (SearchTask *)&D_80162978[D_8015169C];
    SearchTask *p;
    MATRIX unused;
    VECTOR unused2;
    short i;
    short dist;

    if (D_80062D98)
        return;
    if (!t->frame) {
        search_dist.vx = t->to.vx - t->pos.vx;
        search_dist.vy = t->to.vy - t->pos.vy;
        search_dist.vz = t->to.vz - t->pos.vz;
        dist = SquareRoot0(search_dist.vx * search_dist.vx + search_dist.vy * search_dist.vy +
                           search_dist.vz * search_dist.vz);
        for (i = 0; i < 4; i++) {
            p = (SearchTask *)&D_80162978[battle_task_start((void (*)(void))search_beam_task)];
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
            p->to.vy = ratan2(t->to.vx - t->pos.vx, t->to.vz - t->pos.vz);
            p->beam = i;
            p->dist = dist;
            p->length = dist * 0x1500 / 2800;
        }
    }
    if (t->frame == 16)
        battle_queue_target_hit(t->target);
    if (++t->frame == 40) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

/* A target: its clock from the attacker's bone 9, turned toward the target's hit bone. */
void search_target(int target, int attacker)
{
    SearchTask *t = (SearchTask *)&D_80162978[battle_task_start(search_target_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    d.vx = t->to.vx - t->pos.vx;
    d.vy = t->to.vy - t->pos.vy;
    d.vz = t->to.vz - t->pos.vz;
    battle_look_matrix(&d, &search_look);
    t->target = target;
}

void search_start(int targets, int attacker)
{
    battle_task_start(search_flip_task);
    battle_queue_tim(search_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, search_target);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0x400, 10);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x62, attacker, 0x40);
}
