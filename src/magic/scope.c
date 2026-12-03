/* MAGIC/SCOPE.BIN: 0x801B0000-0x801B0028 read-only data (two local initialisers), its code to 0x801B0DD8, then its
 * texture, two beam models, the sparks' flipbooks and draw records, and the two packet buffers. The stage fades to
 * black and four beams sweep from the attacker's bone 9 to the targets' middle, swaying, fading in over 8 frames and out
 * from 25; two of them shed sparks (a flipbook, then a second) at the far end. The targets are hit on 32 and the stage
 * fades back on 40. Effect 0x62 plays at the attacker. GCC 2.6.3, ASPSX 2.21, -G0, MASPSXFLAGS=--expand-div (the
 * targets' middle divides with checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task here: the clock (pos the attacker's bone 9, to the targets' middle), a beam (from pos, length its y scale,
 * which of the four), a spark at pos (which flipbook). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to; /* a beam's: to.vy its heading */
    short length;
    short beam; /* odd: wide, drawn bright, no sparks; 0-1 sway one way, 2-3 the other */
    short dist; /* a beam's: from the attacker to the targets */
    short book; /* a spark's flipbook, 0 then 1 */
} ScopeTask;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */

int rand(void);
int rsin(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);

extern unsigned char scope_texture[];       /* the texture */
extern unsigned char scope_beam_wide[], scope_beam_narrow[]; /* the beams: wide, narrow */
extern int scope_spark_book0[], scope_spark_book1[];   /* the sparks' two flipbooks: the frame count at +4 */
extern BattleSpriteSet scope_sparks;       /* the sparks */
extern short scope_fade;                 /* the beams' fade, 0-8 */
extern BattleDraw scope_beam_draw;            /* the beams */
extern SVECTOR scope_dir;               /* to the targets' middle */
extern MATRIX scope_look;                /* turned toward the targets' middle */
extern short scope_targets;                 /* the targets */
extern unsigned char scope_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *scope_packet;                 /* the next free packet */

/* The middle of the targets' hit bones. */
void scope_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* (0, base +- range, 0) tipped at random up to 400 about x and z. Nothing calls it. */
void scope_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to pos under the camera, scaled, turned by rot, pulled dist toward the eye. Nothing calls it. */
void scope_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void scope_flip_task(void)
{
    ScopeTask *t = (ScopeTask *)&D_80162978[D_8015169C];

    scope_packet = scope_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Puts the camera's turn, scaled, then rot under it: nothing calls it. */
void scope_place_scaled_unused(SVECTOR *pos, SVECTOR *rot, short scale)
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

/* A spark at pos through its first flipbook, then its second. */
void scope_spark_task(void)
{
    int *books[2] = { scope_spark_book0, scope_spark_book1 };
    ScopeTask *t = (ScopeTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2400, 0);
    scope_sparks.data = books[t->book];
    scope_sparks.frame = t->frame;
    scope_packet = battle_draw_sprite_set(&scope_sparks, D_801517C0->ot, 12, scope_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= books[t->book][1]) {
        if (!t->book) {
            t->book = 1;
            t->frame = 0;
        } else {
            t->state = -1;
        }
    }
}

/* A beam swaying out from pos toward the targets, 32 frames; the narrow ones shed a spark at its end each frame. An int
 * that falls off its end: the game's keeps v0 live to the return. */
int scope_beam_task(void)
{
    ScopeTask *t = (ScopeTask *)&D_80162978[D_8015169C];
    ScopeTask *p;
    MATRIX m, unused;
    SVECTOR rot, sway, end;
    VECTOR scale;
    long flag;
    short side;
    int a;

    side = (t->beam >> 1) * 2 - 1;
    sway.vx = rot.vx = rsin(t->frame << 8) / 40 * side;
    a = rsin(t->frame << 7) >> 4;
    rot.vz = 0;
    sway.vz = 0;
    rot.vx -= 0x400;
    sway.vy = rot.vy = a * side;
    RotMatrixYXZ(&rot, &m);
    MulMatrix0(&scope_look, &m, &m);
    scale.vy = t->length;
    scale.vx = scale.vz = !(t->beam & 1) ? 0x3000 : 0x4000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    scope_beam_draw.model = !(t->beam & 1) ? scope_beam_narrow : scope_beam_wide;
    scope_beam_draw.shade = !(t->beam & 1) ? 0x1000 - scope_fade * 32 : 0x1000 - scope_fade * 24;
    scope_packet = battle_draw_part(&scope_beam_draw, D_801517C0->ot, 12, scope_packet);
    if (!D_80062D98) {
        if (!(t->beam & 1)) {
            p = (ScopeTask *)&D_80162978[battle_task_start(scope_spark_task)];
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
            end.vx = 0;
            end.vy = 0;
            end.vz = t->dist;
            RotMatrixYXZ(&sway, &m);
            MulMatrix0(&scope_look, &m, &m);
            m.t[0] = p->pos.vx;
            m.t[1] = p->pos.vy;
            m.t[2] = p->pos.vz;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&end, &p->pos, &flag);
            p->to.vx = 0;
            p->to.vy = t->to.vy;
            p->to.vz = 0;
            p->book = 0;
        }
        if (t->frame < 8)
            scope_fade++;
        if (t->frame >= 25)
            scope_fade--;
        if (++t->frame == 32)
            t->state = -1;
    }
    FALL_OFF;
}

/* The clock, 40 frames: the four beams, the hits on 32, the stage faded back at the end. */
void scope_clock_task(void)
{
    ScopeTask *t = (ScopeTask *)&D_80162978[D_8015169C];
    ScopeTask *p;
    MATRIX unused; /* the game's frame has room for these */
    VECTOR unused2;
    short i;
    short dist;

    if (D_80062D98)
        return;
    if (!t->frame) {
        scope_dir.vx = t->to.vx - t->pos.vx;
        scope_dir.vy = t->to.vy - t->pos.vy;
        scope_dir.vz = t->to.vz - t->pos.vz;
        dist = SquareRoot0(scope_dir.vx * scope_dir.vx + scope_dir.vy * scope_dir.vy +
                           scope_dir.vz * scope_dir.vz);
        for (i = 0; i < 4; i++) {
            p = (ScopeTask *)&D_80162978[battle_task_start((void (*)(void))scope_beam_task)];
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
            p->to.vy = ratan2(t->to.vx - t->pos.vx, t->to.vz - t->pos.vz);
            p->beam = i;
            p->dist = dist;
            p->length = dist * 0x1500 / 2800;
        }
    }
    if (t->frame == 32) {
        for (i = 0; i < 10; i++)
            if (D_80151774 >> i & 1)
                battle_queue_target_hit(i);
    }
    if (++t->frame == 40) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

void scope_start(int targets, int attacker)
{
    ScopeTask *t;
    SVECTOR d;

    battle_queue_tim(scope_texture, 0, 0, 0);
    battle_task_start(scope_flip_task);
    scope_targets = targets;
    t = (ScopeTask *)&D_80162978[battle_task_start(scope_clock_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    scope_targets_middle(targets, &t->to);
    d.vx = t->to.vx - t->pos.vx;
    d.vy = t->to.vy - t->pos.vy;
    d.vz = t->to.vz - t->pos.vz;
    battle_look_matrix(&d, &scope_look);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0x400, 10);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x62, attacker, 0x40);
}
