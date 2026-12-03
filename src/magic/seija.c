/* MAGIC/SEIJA.BIN: 0x801B0000-0x801B0DE8, then its texture, flipbooks, models and draw records, and its packet buffers
 * (zeros in the file) to 0x801D7538. CHI.BIN's leaps with more to them: the attacker leaps from target to target, up to
 * fifteen blows on the frames of seija_blow_frames, each a trail on its weapon bone, then a hit, the target's flipbook 0x23,
 * a dust flipbook, 30 sparks flying off, a swelling ring under the target, a white flash and sound 0x155; the screen
 * dims meanwhile. */

#include "magic.h"

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} SeijaFlipbook;

typedef struct {
    SeijaFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} SeijaSprites;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14[3];
    short kind; /* a flipbook or a frame */
    short pad1C;
    short attacker;
} SeijaTask;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's far colour */
extern unsigned char D_801517F0[]; /* by hit: the actor */

int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(SeijaSprites *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_trail(int bone, int length, unsigned int rgb, int fade, int frames);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_start_actor_flipbook(int actor, int kind, int scale);
int battle_pan_of(SVECTOR *v);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_ease_start(int to, int n);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern unsigned char seija_texture[]; /* the texture */
extern unsigned char seija_ring_model1[], seija_ring_model0[]; /* the ring's two models */
extern unsigned char seija_result[]; /* handed back to BATTLE.X */
extern SeijaSprites seija_glow; /* a glow */
extern SeijaFlipbook *seija_glow_books[3]; /* its flipbooks */
extern SeijaSprites seija_dust; /* the dust */
extern SeijaFlipbook *seija_dust_books[3]; /* its flipbooks */
extern SeijaSprites seija_spark; /* a spark */
extern BattleDraw seija_ring_draw; /* the ring */
extern SVECTOR seija_ring_rot; /* its turn */
extern short seija_leap_frames[16]; /* the frame each leap starts on, and the end of the last */
extern short seija_blow_frames[15]; /* the frame each blow lands on */
extern short seija_blow; /* the blow */
extern short seija_blow_wait; /* frames to the blow */
extern SVECTOR seija_target_pos; /* the target's place; then a spark's speed */
extern SVECTOR seija_land_pos; /* where the attacker lands */
extern short seija_target; /* the target */
extern short seija_attacker; /* the attacker */
extern unsigned char seija_packets[2][0x8000]; /* the packets of this frame and the last */
extern unsigned int *seija_packet; /* the next free packet */
extern short seija_targets; /* the targets */
extern SVECTOR seija_targets_middle; /* their middle */

void seija_begin(int targets, int attacker);

/* an actor's place and turn, as the game reaches them */
#define POS(a) (&D_801518E4[a].node.pos)
#define ROT(a) (&D_801518E4[a].node.rot)

void *seija_start(int targets, int attacker)
{
    seija_begin(targets, attacker);
    return seija_result;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void seija_flip_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];

    seija_packet = (unsigned int *)seija_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A glow rising and fading, 10 frames; nothing here starts it. */
void seija_glow_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1000, 0);
    seija_glow.book = seija_glow_books[t->kind];
    seija_glow.r = seija_glow.g = seija_glow.b = 0x80 - t->frame * 12;
    D_80163C74 = battle_draw_sprite_set(&seija_glow, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vy -= 400;
    if (++t->frame == 10)
        t->state = -1;
}

/* The dust on a target: one of three flipbooks, played through. */
void seija_dust_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    seija_dust.book = seija_dust_books[t->kind];
    seija_dust.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&seija_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == seija_dust_books[t->kind]->frames)
        t->state = -1;
}

/* A spark flying off a target, fading, 8 frames. */
void seija_spark_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    seija_spark.frame = t->kind;
    seija_spark.r = seija_spark.g = seija_spark.b = 0x80 - t->frame * 16;
    D_80163C74 = battle_draw_sprite_set(&seija_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 8)
        t->state = -1;
}

/* The ring under a target: spinning, swelling out and flattening, two layers growing brighter, 10 frames. */
void seija_ring_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    seija_ring_rot.vy = t->frame * 512;
    RotMatrix(&seija_ring_rot, &m);
    scale.vx = scale.vz = rsin(t->frame * 102) * 0x7F00 >> 12;
    scale.vy = 0x1800 - (rsin(t->frame * 102) * 0x1000 >> 12);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    seija_ring_draw.shade = t->frame * 409;
    seija_ring_draw.model = seija_ring_model0;
    seija_packet = battle_draw_part(&seija_ring_draw, D_801517C0->ot, 12, seija_packet);
    seija_ring_draw.model = seija_ring_model1;
    seija_packet = battle_draw_part(&seija_ring_draw, D_801517C0->ot, 12, seija_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 10)
        t->state = -1;
}

/* Starts the ring at pos; 12 frames. */
void seija_ring_start_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];
    SeijaTask *n;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (SeijaTask *)&D_80162978[battle_task_start(seija_ring_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (++t->frame == 12)
        t->state = -1;
}

/* The leaps and blows, 170 frames. */
void seija_leap_task(void)
{
    SeijaTask *t = (SeijaTask *)&D_80162978[D_8015169C];
    SeijaTask *n;
    BattleHitRequest *hit;
    MATRIX m;
    SVECTOR r;
    long flag;
    short target, angle, dist, i;

    if (D_80062D98)
        return;
    if (seija_blow < 15 && t->frame == seija_leap_frames[seija_blow]) {
        seija_attacker = t->attacker;
        target = D_801517F0[seija_blow];
        seija_target_pos.vx = POS(target)->vx;
        seija_target_pos.vy = POS(target)->vy;
        seija_target_pos.vz = POS(target)->vz;
        seija_target = target;
        angle = rand() % 4096;
        dist = D_801518E4[seija_target].size + 1500;
        seija_land_pos.vx = seija_target_pos.vx + (rsin(angle) * dist >> 12);
        seija_land_pos.vy = 0;
        seija_land_pos.vz = seija_target_pos.vz + (rcos(angle) * dist >> 12);
        POS(t->attacker)->vx = seija_land_pos.vx;
        POS(t->attacker)->vy = seija_land_pos.vy;
        POS(t->attacker)->vz = seija_land_pos.vz;
        ROT(t->attacker)->vx = 0;
        ROT(t->attacker)->vy = angle;
        ROT(t->attacker)->vz = 0;
        seija_blow_wait = seija_blow_frames[seija_blow] - seija_leap_frames[seija_blow];
        battle_trail((int)&D_801518E4[seija_attacker].bones[D_801518E4[seija_attacker].bone[6]], 200, 0x208020, 4,
                     seija_leap_frames[seija_blow + 1] - seija_leap_frames[seija_blow]);
    }
    if (seija_blow_wait > 0 && !--seija_blow_wait) {
        hit = battle_new_hit_request(10);
        hit->actor = seija_target;
        hit->x10 = seija_blow;
        battle_start_actor_flipbook(seija_target, 0x23, 0xC00);
        n = (SeijaTask *)&D_80162978[battle_task_start(seija_dust_task)];
        battle_bone_position(seija_target, D_801518E4[seija_target].bone[0], &n->pos);
        n->kind = rand() % 3;
        for (i = 0; i < 30; i++) {
            n = (SeijaTask *)&D_80162978[battle_task_start(seija_spark_task)];
            battle_bone_position(seija_target, D_801518E4[seija_target].bone[0], &n->pos);
            seija_target_pos.vx = 0;
            seija_target_pos.vy = 0;
            seija_target_pos.vz = rand() % 200 + 200;
            r.vx = rand() % 4096;
            r.vy = rand() % 4096;
            r.vz = 0;
            RotMatrixZYX(&r, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&seija_target_pos, &n->vel, &flag);
            n->kind = rand() % 3;
        }
        n = (SeijaTask *)&D_80162978[battle_task_start(seija_ring_start_task)];
        battle_bone_position(seija_target, D_801518E4[seija_target].bone[0], &n->pos);
        n->pos.vy = 0;
        snd_request.id = 0x21;
        snd_request.arg[0] = battle_pan_of(&seija_target_pos);
        snd_request.arg[1] = 0x155;
        snd_request.arg[2] = 0x142;
        snd_submit_request();
        D_80163C74 = battle_flash_view(0x80, 0x80, 0x80);
        seija_blow++;
    }
    if (++t->frame == 170) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void seija_begin(int targets, int attacker)
{
    battle_task_start(seija_flip_task);
    battle_queue_tim(seija_texture, 0, 0, 0);
    seija_targets = targets;
    battle_targets_middle(targets, &seija_targets_middle);
    ((SeijaTask *)&D_80162978[battle_task_start(seija_leap_task)])->attacker = attacker;
    D_800F5B71 = 0;
    D_800F5B70 = 0;
    D_800F5B72 = 0x40;
    battle_ease_start(0x1000, 10);
}
