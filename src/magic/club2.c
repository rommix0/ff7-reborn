/* MAGIC/CLUB2.BIN: 0x801B0000-0x801B2EC0, then its texture, models, sprites and the packet buffers. Club1's swing,
 * close-up and throw, but the club lands on the first target in a burst: a flash, a shock and a ring facing the
 * camera, streaks, sparks, rocks flying out and landing in dust, and the screen fades to white and back. GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* What the club's tasks share: +4 the club's place, then how it moves. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the arm's length while swung */
    short vx, vy, vz; /* per frame */
    short pad12;
    short turn;
    short pad16;
    short scale;
} ClubTask;

/* The burst's pieces: a rock (+0xC its speed, then its model, spins and size), a puff of dust, the flash, shock and
 * ring, a streak (+0xC where it heads), a spark. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* a rock's pos.pad: the frames it flies */
    SVECTOR to; /* a rock's speed; to.pad its model */
    short rx, drx; /* a puff's: ry, dry */
    short rz, drz;
    short size, dsize; /* a puff's: its width and height */
} ClubPiece;

/* The burst at the target: +0x1C how big. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad[8];
    short size;
} ClubBurst;

/* A flipbook as battle_draw_sprite_set draws it, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} ClubSprites;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_effect_at_bone(int actor, int effect);
int battle_pan_of(SVECTOR *v);
unsigned int *battle_draw_sprite_set(void *set, unsigned int *ot, int shift, unsigned int *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);

extern BattleVec D_80158D00; /* the camera's eye */
extern unsigned char D_800F5B70[3]; /* the screen's fade colour */
extern struct {
    short v;
} D_800F5B74; /* the screen's fade */

extern unsigned char club2_tim[]; /* the texture (a TIM) */
extern unsigned char club2_club_model[]; /* the club */
extern unsigned char club2_dust_model[]; /* a puff of dust */
extern unsigned char club2_flash_model[]; /* the flash */
extern unsigned char club2_ring_model[]; /* the ring */
extern unsigned char *club2_rock_models[6]; /* the rocks */
extern unsigned char *club2_shock_models[10]; /* the shock's frames */
extern VECTOR club2_up; /* up: 0, 1, 0 */
extern VECTOR club2_burst_ahead; /* ahead: 0, 0, -1 */
extern VECTOR club2_ahead; /* ahead: 0, 0, -1 */
extern VECTOR club2_across; /* across: 1, 0, 0 */
extern ClubSprites club2_streaks, club2_streaks2; /* the streaks */
extern ClubSprites club2_sparks; /* the sparks */
extern unsigned char club2_packets0[0xC000], club2_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *club2_packet; /* the next free packet */
extern int *club2_flip; /* the flip task's record */
extern int club2_targets; /* the targets */
extern int club2_target; /* the first target */
extern int club2_attacker; /* the attacker */
extern SVECTOR club2_hand; /* the attacker's hand, raised; .pad the attacker's facing; later where the burst faces from */
extern MATRIX club2_facing; /* turns the burst to face the camera */
extern VECTOR club2_hand_ahead, club2_hand_across; /* the attacker's ahead and across */

void club2_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void club2_flip_task(void)
{
    club2_packet = !D_800F8368 ? (unsigned int *)club2_packets0 : (unsigned int *)club2_packets1;
    if (D_80162080 < 2)
        *club2_flip = -1;
}

void club2_start(int targets, int attacker)
{
    club2_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int club2_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;
    VECTOR unused;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The rotation by angle about a unit axis. */
void club2_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void club2_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx, y = axis->vy, z = axis->vz;
    int xx = x * x >> 12, yy = y * y >> 12, zz = z * z >> 12;
    int xy, xz, yz;

    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    xy = (x * y >> 12) * (0x1000 - c) >> 12;
    m->m[0][1] = xy - (z * s >> 12);
    xz = (x * z >> 12) * (0x1000 - c) >> 12;
    m->m[0][2] = xz + (y * s >> 12);
    m->m[1][0] = xy + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    yz = (y * z >> 12) * (0x1000 - c) >> 12;
    m->m[1][2] = yz - (x * s >> 12);
    m->m[2][0] = xz - (y * s >> 12);
    m->m[2][1] = yz + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/club2/nonmatchings/club2", club2_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void club2_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dist;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dist = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dist * n->vx >> 12;
    p->vy -= dist * n->vy >> 12;
    p->vz -= dist * n->vz >> 12;
}

/* How far up from a the plane through b with the normal n is. */
short club2_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((n->vx * up.vx + n->vy * up.vy + n->vz * up.vz) >> 12);
}

/* The club in the attacker's raised hand: swung back over 9 frames, then thrown up from frame 8 to 18. */
void club2_swing_task(void)
{
    ClubTask *t = (ClubTask *)&D_80162978[D_8015169C];
    SVECTOR flip, rot, arm;
    MATRIX m, tilt;
    VECTOR scale;
    int angle;

    angle = 0x400;
    if (t->frame < 9)
        angle = t->frame << 7;
    rot.vx = 0;
    rot.vy = club2_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    club2_axis_matrix(-angle, &tilt, &club2_across);
    MulMatrix2(&m, &tilt);
    arm.vx = 0;
    arm.vy = t->pos.pad;
    arm.vz = 0;
    ApplyMatrixSV(&tilt, &arm, &arm);
    flip.vx = 0;
    flip.vy = 0;
    flip.vz = 0x800;
    RotMatrix(&flip, &m);
    MulMatrix2(&tilt, &m);
    m.t[0] = t->pos.vx + arm.vx;
    m.t[1] = t->pos.vy + arm.vy;
    m.t[2] = t->pos.vz + arm.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = club2_club_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    club2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 18)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= 8) {
        t->pos.vy += t->vy;
        t->vy += t->vy / 6;
    }
    t->frame++;
}

/* The cut to the club spinning up close in front of the camera: rises, hangs, turns, then drops away. */
void club2_closeup_task(void)
{
    ClubTask *t = (ClubTask *)&D_80162978[D_8015169C];
    SVECTOR tilt, rot, unused;
    MATRIX m, turn;
    VECTOR scale;

    tilt.vx = 0x400;
    tilt.vy = 0;
    tilt.vz = 0;
    RotMatrix(&tilt, &m);
    m.t[0] = 0;
    m.t[1] = t->pos.vy - 40;
    m.t[2] = 0x380;
    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &turn);
    MulMatrix2(&turn, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = club2_club_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    club2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 48)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 8) {
        t->pos.vy += t->vy;
        t->vy -= t->vy >> 5;
        if (t->vy < 2)
            t->vy = 1;
    } else if (t->frame < 40) {
        t->pos.vy = (unsigned int)(rsin((t->frame - 8) << 7) * 3) >> 9;
        if (t->frame >= 22 && t->frame < 34)
            t->turn -= 0xAA;
    } else {
        t->pos.vy += t->vy;
        t->vy += t->vy >> 2;
    }
    t->frame++;
}

/* The club flying at the target, speeding up and fading from frame 12; at frame 10 the target's hit effect. */
void club2_throw_task(void)
{
    ClubTask *t = (ClubTask *)&D_80162978[D_8015169C];
    SVECTOR rot, unused1, unused2;
    MATRIX m, unused3;
    VECTOR scale;
    int pan;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0x800;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = club2_club_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 12) * 16;
    }
    club2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 10) {
        pan = battle_pan_of(&t->pos);
        if (pan > 64)
            battle_effect_at_bone(club2_target, 0x118);
        else
            battle_effect_at_bone(club2_target, 0x18);
        battle_sound(0x20, pan, 0x1D8);
    }
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx += t->vx >> 4;
    t->vz += t->vz >> 4;
}

/* The effect's timeline: the swing at frame 2, the close-up at 24, the throw at 72; done at 90. */
void club2_timeline_task(void)
{
    ClubTask *t = (ClubTask *)&D_80162978[D_8015169C];
    ClubTask *c;
    SVECTOR unused;
    MATRIX m;
    VECTOR dir, axis;
    int n, turn;

    if (D_80062D98)
        return;
    if (t->frame == 2) {
        c = (ClubTask *)&D_80162978[battle_task_start(club2_swing_task)];
        c->pos = club2_hand;
        n = D_801518E4[club2_attacker].node.pos.vy - club2_hand.vy;
        if (n < 0)
            n = -n;
        c->vy = -300;
        c->pos.pad = n;
        c->scale = 0x2000;
        battle_sound(0x20, battle_pan_of(&club2_hand), 0x1D5);
    }
    if (t->frame == 24) {
        c = (ClubTask *)&D_80162978[battle_task_start(club2_closeup_task)];
        c->pos.vy = -266;
        c->vy = 33;
        c->turn = 0;
        battle_sound(0x20, 0x40, 0x1D6);
    }
    if (t->frame == 72) {
        battle_bone_position(club2_target, D_801518E4[club2_target].bone[0], &t->pos);
        dir.vx = t->pos.vx - D_80158D00.x;
        dir.vy = 0;
        dir.vz = t->pos.vz - D_80158D00.z;
        n = SquareRoot0(VectorNormal(&dir, &dir)) / 12;
        turn = club2_angle_axis(&club2_ahead, &dir, &axis);
        club2_axis_matrix(turn, &m, &axis);
        ApplyMatrixLV(&m, &club2_ahead, &dir);
        if (axis.vy < 0)
            turn = -turn;
        c = (ClubTask *)&D_80162978[battle_task_start(club2_throw_task)];
        c->pos.vx = D_80158D00.x;
        c->pos.vy = t->pos.vy;
        c->pos.vz = D_80158D00.z;
        c->vx = n * dir.vx >> 12;
        c->vy = 0;
        c->vz = n * dir.vz >> 12;
        c->turn = turn;
        c->scale = 0x2666;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1D7);
    }
    if (t->frame >= 90)
        t->state = -1;
    t->frame++;
}

/* The attacker's raised hand, its facing, and its ahead and across. */
void club2_find_hand(void)
{
    SVECTOR rot;
    MATRIX m;

    battle_bone_position(club2_attacker, D_801518E4[club2_attacker].bone[10], &club2_hand);
    club2_hand.vy -= 0xE0;
    club2_hand.pad = D_801518E4[club2_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vy = club2_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &club2_ahead, &club2_hand_ahead);
    ApplyMatrixLV(&m, &club2_across, &club2_hand_across);
}

/* A puff of dust: spreads and flattens out, fading over 10 frames. */
void club2_dust_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->rx;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->size;
    scale.vy = t->dsize;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = club2_dust_model;
    DRAW->flags = 0x28;
    DRAW->uv = 0;
    DRAW->shade = 0x80 - t->frame * 12;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    club2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->drx;
    t->drx -= t->drx >> 3;
    t->frame++;
    t->size += t->size >> 3;
    t->dsize -= t->dsize >> 3;
}

/* A rock: flies its frames, slowing, then lands in a puff of dust. */
void club2_rock_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    ClubPiece *c;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = club2_rock_models[t->to.pad];
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    club2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= t->pos.pad + 4 || t->pos.vy >= -120) {
        c = (ClubPiece *)&D_80162978[battle_task_start(club2_dust_task)];
        c->pos = t->pos;
        c->pos.vy = 0;
        c->rx = t->rx;
        c->drx = rand() % 68 + 78;
        c->size = t->size + (0x100 + rand() % 512);
        c->dsize = t->size << 1;
        t->state = -1;
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    t->to.vx -= t->to.vx >> 6;
    t->to.vy -= t->to.vy >> 6;
    t->to.vz -= t->to.vz >> 6;
    t->frame++;
    t->rx += t->drx;
    t->rz += t->drz;
    t->size += t->dsize;
    t->dsize += t->dsize >> 6;
}

/* A streak from the burst toward where it heads, facing the camera, stretched by the distance. */
void club2_streak_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR scale, dir, axis;
    int len;
    unsigned char c;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    MulMatrix2(&club2_facing, &m);
    dir.vx = t->to.vx - t->pos.vx;
    dir.vy = t->to.vy - t->pos.vy;
    dir.vz = t->to.vz - t->pos.vz;
    len = SquareRoot0(VectorNormal(&dir, &dir));
    club2_axis_matrix(club2_angle_axis(&club2_up, &dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    scale.vx = scale.vz = 0x2000;
    scale.vy = (len << 12) / 1920;
    if (scale.vy > 0x7FFF)
        scale.vy = 0x7FFF;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame < 12)
        club2_streaks.frame = t->frame;
    else
        club2_streaks.frame = (t->frame - 12) % 4 + 12;
    c = t->frame < 36 ? 0x80 : 0x80 - (t->frame - 36) * 10;
    club2_streaks.r = club2_streaks.g = club2_streaks.b = c;
    club2_packet = battle_draw_sprite_set(&club2_streaks, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 48)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The other streak. */
void club2_streak2_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR scale, dir, axis;
    int len;
    unsigned char c;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    MulMatrix2(&club2_facing, &m);
    dir.vx = t->to.vx - t->pos.vx;
    dir.vy = t->to.vy - t->pos.vy;
    dir.vz = t->to.vz - t->pos.vz;
    len = SquareRoot0(VectorNormal(&dir, &dir));
    club2_axis_matrix(club2_angle_axis(&club2_up, &dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    scale.vx = scale.vz = 0x2000;
    scale.vy = (len << 12) / 1920;
    if (scale.vy > 0x7FFF)
        scale.vy = 0x7FFF;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame < 4)
        club2_streaks2.frame = t->frame;
    else
        club2_streaks2.frame = (t->frame - 4) % 4 + 4;
    c = t->frame < 36 ? 0x80 : 0x80 - (t->frame - 36) * 10;
    club2_streaks2.r = club2_streaks2.g = club2_streaks2.b = c;
    club2_packet = battle_draw_sprite_set(&club2_streaks2, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 48)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* A spark: 3 frames of its flipbook. */
void club2_spark_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];

    club2_sparks.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 4));
    club2_packet = battle_draw_sprite_set(&club2_sparks, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 3)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The ring: spins, fogged in over 8 frames and out from frame 46. */
void club2_ring_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d = DRAW;

    rot.vx = t->rx;
    rot.vy = t->rz;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = club2_ring_model;
    d->flags = 0xA8;
    d->uv = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame < 8)
        d->shade = 0x1000 - t->frame * 512;
    else if (t->frame >= 46)
        d->shade = (t->frame - 46) * 512;
    else
        d->shade = 0;
    SetFarColor(0, 0, 0);
    club2_packet = battle_draw_part(d, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 54)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->drx;
    t->rz += t->drz;
    t->frame++;
}

/* The shock: a 10-frame loop of models, fading in over 8 frames and out from frame 46. */
void club2_shock_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;

    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = club2_shock_models[t->frame % 10];
    d->flags = 0x28;
    d->uv = 0;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame < 8)
        DRAW->shade = t->frame * 24;
    else if (t->frame >= 46)
        DRAW->shade = 0xC0 - (t->frame - 46) * 24;
    else
        DRAW->shade = 0xC0;
    club2_packet = battle_draw_part(d, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 54)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->drx;
    t->rz += t->drz;
    t->frame++;
}

/* The flash: flickers on a 6-frame cycle. */
void club2_flash_task(void)
{
    ClubPiece *t = (ClubPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;
    short n;

    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = club2_flash_model;
    d->flags = 0x28;
    d->uv = 0;
    d->shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    n = t->frame % 6;
    if (n < 3)
        DRAW->shade = n * 42;
    else
        DRAW->shade = 0x80 - (n - 3) * 42;
    club2_packet = battle_draw_part(d, D_801517C0->ot, 12, club2_packet);
    if (t->frame >= 54)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->drx;
    t->rz += t->drz;
    t->frame++;
}

/* The burst at the target: faces the camera each frame; the flash, shock and ring at once, streaks at frame 6, a spark
 * a frame from 10 to 49, a rock every other frame from 14 to 39, the hit at 55; done at 60. */
void club2_burst_task(void)
{
    ClubBurst *t = (ClubBurst *)&D_80162978[D_8015169C];
    ClubPiece *c;
    VECTOR dir, axis;
    int i, j, range, half, scale;
    short third;

    dir.vx = D_80158D00.x - ((club2_hand.vx + t->pos.vx) >> 1);
    dir.vy = 0;
    dir.vz = D_80158D00.z - ((club2_hand.vz + t->pos.vz) >> 1);
    VectorNormal(&dir, &dir);
    club2_axis_matrix(club2_angle_axis(&club2_burst_ahead, &dir, &axis), &club2_facing, &axis);
    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (ClubPiece *)&D_80162978[battle_task_start(club2_flash_task)];
        c->pos = club2_hand;
        c->rx = 0;
        c->drx = rand() % 72 + 64;
        c->rz = 0;
        c->drz = rand() % 58 + 44;
        c->size = 0x5B6;
    }
    if (!t->frame) {
        c = (ClubPiece *)&D_80162978[battle_task_start(club2_shock_task)];
        c->pos = club2_hand;
        c->rx = 0xE0;
        c->drx = -(rand() % 30 + 24);
        c->rz = -100;
        c->drz = rand() % 20 + 12;
        c->size = 0x560;
    }
    if (!t->frame) {
        c = (ClubPiece *)&D_80162978[battle_task_start(club2_ring_task)];
        c->pos = club2_hand;
        c->rx = 0x12;
        c->drx = -(rand() % 40 + 36);
        c->rz = 0x24;
        c->drz = rand() % 32 + 22;
        c->size = 0x53B;
    }
    if (t->frame == 6) {
        half = t->size;
        range = half * 2;
        for (i = 0; i < 5; i++) {
            c = (ClubPiece *)&D_80162978[battle_task_start(club2_streak_task)];
            c->pos = club2_hand;
            c->to = t->pos;
            c->to.vx += rand() % range - half;
            c->to.vy = 0;
            c->to.vz += rand() % range - half;
        }
        for (i = 0; i < 5; i++) {
            c = (ClubPiece *)&D_80162978[battle_task_start(club2_streak2_task)];
            c->pos = club2_hand;
            c->to = t->pos;
            c->to.vx += rand() % range - half;
            c->to.vy = 0;
            c->to.vz += rand() % range - half;
        }
    }
    if (t->frame >= 10 && t->frame < 50) {
        scale = 0xC80;
        range = t->size;
        half = range >> 1;
        for (j = 0; j < 1; j++) {
            c = (ClubPiece *)&D_80162978[battle_task_start(club2_spark_task)];
            c->pos = t->pos;
            c->pos.vx += rand() % range - half;
            c->pos.vy += rand() % range - half;
            c->pos.vz += rand() % range - half;
            c->size = scale * (rand() % 3584 + 0xA00) >> 12;
        }
    }
    if (t->frame >= 14 && t->frame < 40 && t->frame & 1) {
        i = rand() % 4 + 12;
        third = t->size / 3;
        half = third * 2;
        range = third * 4;
        c = (ClubPiece *)&D_80162978[battle_task_start(club2_rock_task)];
        c->pos = club2_hand;
        c->pos.pad = i;
        c->to = t->pos;
        c->to.vx += rand() % range - half;
        c->to.vy = 0;
        c->to.vz += rand() % range - half;
        c->to.vx = (c->to.vx - c->pos.vx) / i;
        c->to.vy = (c->to.vy - c->pos.vy) / i;
        c->to.vz = (c->to.vz - c->pos.vz) / i;
        c->to.pad = rand() % 6;
        c->rz = 0;
        c->rx = 0;
        c->drx = rand() % 96 + 48;
        c->drz = c->drx >> 1;
        scale = rand() % 3584 + 0xA00;
        c->size = scale * 1764 >> 13;
        c->dsize = (scale * 1764 >> 13) / i;
    }
    if (t->frame == 55)
        battle_queue_target_hit(club2_target);
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

/* Starts the burst at the target, sized by it, and faces it from the attacker's hand. */
void club2_burst(int target, int attacker)
{
    ClubBurst *b = (ClubBurst *)&D_80162978[battle_task_start(club2_burst_task)];
    SVECTOR unused;
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &b->pos);
    size = D_801518E4[target].size + 0x2A0;
    if (size > 0x76C)
        size = 0x76C;
    b->size = size;
    battle_bone_position(attacker, D_801518E4[attacker].bone[10], &club2_hand);
    club2_hand.vy -= 0x1F8;
    battle_sound(0x20, battle_pan_of(&b->pos), 0x1D9);
}

/* The burst at frame 90; the screen fades to white from 78, holds, and fades back from 142 to 150. */
void club2_hit_task(void)
{
    ClubTask *t = (ClubTask *)&D_80162978[D_8015169C];
    int fade;

    if (D_80062D98)
        return;
    if (t->frame == 90)
        club2_burst(club2_target, club2_attacker);
    if (t->frame < 78)
        fade = 0;
    else if (t->frame < 90) {
        D_800F5B70[0] = D_800F5B70[1] = D_800F5B70[2] = 0;
        fade = (t->frame - 78) * 341;
    } else if (t->frame >= 142)
        fade = 0x1000 - ((t->frame - 142) << 9);
    else
        fade = 0x1000;
    if (t->frame >= 150) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B74.v = fade;
    t->frame++;
}

/* Runs once: starts the timeline and the burst's at the first target, and finds the attacker's hand. */
void club2_begin_task(void);

#ifdef NON_MATCHING
/* Scheduling: the game loads the tasks' base before shifting the slot (a handful of forms tried). */
void club2_begin_task(void)
{
    SVECTOR at;
    ClubTask *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(club2_target, D_801518E4[club2_target].bone[0], &at);
    t = (ClubTask *)&D_80162978[battle_task_start(club2_timeline_task)];
    t->pos = at;
    club2_find_hand();
    t = (ClubTask *)&D_80162978[battle_task_start(club2_hit_task)];
    t->pos = at;
}
#else
INCLUDE_ASM("asm/magic/club2/nonmatchings/club2", club2_begin_task);
#endif

void club2_setup(int targets, int attacker)
{
    int i, n;

    club2_flip = (int *)&D_80162978[battle_task_start(club2_flip_task)];
    battle_queue_tim(club2_tim, 0, 0, 0);
    club2_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            club2_target = i;
    }
    club2_attacker = attacker;
    battle_task_start(club2_begin_task);
}
