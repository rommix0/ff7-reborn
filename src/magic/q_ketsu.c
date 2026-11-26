/* MAGIC/Q_KETSU.BIN: 0x801B0000-0x801B10A4 (the ball's draw settings, then the code), then its texture, ball model,
 * flipbooks and sprite sets to 0x801BDAE8 and two 48 KB packet buffers. On each target, 4 frames apart: a spinning
 * ball rises from the attacker and flies at the target for 20 frames, shedding rings of sparks that spiral out; from
 * frame 38 orbs spiral off it shedding sparkles, then puffs; the hit at 90 with sound 7, and from 87 to 101 sparkles
 * at the attacker's random bones; sound 0x7E at the start. GCC 2.6.3, ASPSX 2.21, -G0, MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */

/* A target's task: pos the attacker's hit bone, at the target's; 110 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR at;
    short pad14[4];
    short target, attacker;
} QketsuTarget;

/* A sprite at pos: a sparkle, or a puff of flipbook kind. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short kind;
} QketsuSprite;

/* The ball: flies by vel for 20 frames, then sheds orbs and fades. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} QketsuBall;

/* A ring's spark (circles pos at radius, rising by lift) or an orb (circles pos at radius and grows; from frame 30
 * drifts by vel, its radius following the sine of lift). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short angle, size;
    short radius, lift;
    short shrink; /* an orb's size is size x 5 / shrink */
} QketsuSwirl;

extern unsigned char q_ketsu_texture[]; /* the texture (a TIM) */
extern unsigned char q_ketsu_ball_model[]; /* the ball's model */
extern int q_ketsu_sparkle_frames; /* the sparkle's frames */
extern int q_ketsu_spark_frames; /* the spark's frames */
extern int q_ketsu_orb_frames; /* the orb's frames */
extern int q_ketsu_glint_frames; /* the attacker's sparkle's frames */
extern BattleSpriteSet q_ketsu_glint; /* the attacker's sparkle */
extern BattleSpriteSet q_ketsu_puff; /* a puff */
extern BattleFlipbook *q_ketsu_puff_books[2]; /* the puffs' flipbooks */
extern BattleSpriteSet q_ketsu_spark; /* a spark */
extern BattleSpriteSet q_ketsu_sparkle; /* a sparkle */
extern BattleSpriteSet q_ketsu_orb; /* an orb */
extern short q_ketsu_ball_shade; /* the ball's shade */
extern VECTOR q_ketsu_ball_scale; /* the ball's scale */
extern unsigned char q_ketsu_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *q_ketsu_packet; /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void q_ketsu_flip_task(void)
{
    QketsuBall *t = (QketsuBall *)&D_80162978[D_8015169C];

    q_ketsu_packet = (unsigned int *)q_ketsu_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void q_ketsu_glint_task(void)
{
    QketsuSprite *s = (QketsuSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    q_ketsu_glint.frame = s->frame;
    q_ketsu_packet = (unsigned int *)battle_draw_sprite_set(&q_ketsu_glint, D_801517C0->ot, 12, (POLY_FT4 *)q_ketsu_packet);
    if (D_80062D98)
        return;
    if (++s->frame >= q_ketsu_glint_frames)
        s->state = -1;
}

void q_ketsu_puff_task(void)
{
    QketsuSprite *s = (QketsuSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    q_ketsu_puff.frame = s->frame % q_ketsu_puff_books[s->kind]->frames;
    q_ketsu_puff.data = (unsigned char *)q_ketsu_puff_books[s->kind];
    q_ketsu_packet = (unsigned int *)battle_draw_sprite_set(&q_ketsu_puff, D_801517C0->ot, 12, (POLY_FT4 *)q_ketsu_packet);
    if (D_80062D98)
        return;
    s->pos.vy += 100;
    if (++s->frame == 10)
        s->state = -1;
}

void q_ketsu_spark_task(void)
{
    QketsuSwirl *s = (QketsuSwirl *)&D_80162978[D_8015169C];
    SVECTOR p;

    p.vx = s->pos.vx + (rsin(s->angle) * s->radius >> 12);
    p.vz = s->pos.vz + (rcos(s->angle) * s->radius >> 12);
    p.vy = s->pos.vy + s->lift;
    battle_place_scaled(&p, 0x2000, 0);
    q_ketsu_spark.frame = s->frame % q_ketsu_spark_frames;
    q_ketsu_packet = (unsigned int *)battle_draw_sprite_set(&q_ketsu_spark, D_801517C0->ot, 12, (POLY_FT4 *)q_ketsu_packet);
    if (D_80062D98)
        return;
    s->radius -= s->radius / 10;
    s->lift -= 50;
    s->angle += 0x80;
    if (++s->frame == 20)
        s->state = -1;
}

void q_ketsu_sparkle_task(void)
{
    QketsuSprite *s = (QketsuSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    q_ketsu_sparkle.frame = s->frame;
    q_ketsu_packet = (unsigned int *)battle_draw_sprite_set(&q_ketsu_sparkle, D_801517C0->ot, 12, (POLY_FT4 *)q_ketsu_packet);
    if (D_80062D98)
        return;
    if (++s->frame == q_ketsu_sparkle_frames)
        s->state = -1;
}

void q_ketsu_orb_task(void)
{
    BattleTask *tasks = D_80162978;
    QketsuSwirl *o = (QketsuSwirl *)&tasks[D_8015169C];
    QketsuSprite *s;
    SVECTOR p;

    p.vx = o->pos.vx + (rsin(o->angle) * o->radius >> 12);
    p.vy = o->pos.vy + (rcos(o->angle) * o->radius >> 12);
    p.vz = o->pos.vz;
    battle_place_scaled(&p, (short)(o->size * 5 / o->shrink), 0);
    q_ketsu_orb.frame = o->frame % q_ketsu_orb_frames;
    q_ketsu_packet = (unsigned int *)battle_draw_sprite_set(&q_ketsu_orb, D_801517C0->ot, 12, (POLY_FT4 *)q_ketsu_packet);
    if (D_80062D98)
        return;
    if (o->frame < 30)
        o->size += 0xC0;
    if (o->frame >= 30 && o->frame < 40) {
        o->pos.vx += o->vel.vx;
        o->pos.vy += o->vel.vy;
        o->pos.vz += o->vel.vz;
        o->radius = (unsigned)(rsin(o->lift += 0xCC) * 25) >> 8;
        o->angle += 0x200;
        s = (QketsuSprite *)&tasks[battle_task_start(q_ketsu_sparkle_task)];
        s->pos.vx = o->pos.vx + rand() % 800 - 400;
        s->pos.vy = o->pos.vy + rand() % 800 - 400;
        s->pos.vz = o->pos.vz + rand() % 800 - 400;
    }
    if (o->frame > 40) {
        o->size -= 0x100;
        s = (QketsuSprite *)&tasks[battle_task_start(q_ketsu_puff_task)];
        s->pos.vx = o->pos.vx + rand() % 600 - 300;
        s->pos.vy = o->pos.vy + rand() % 600 - 300;
        s->pos.vz = o->pos.vz + rand() % 600 - 300;
        s->kind = rand() & 1;
    }
    if (++o->frame == 60)
        o->state = -1;
}

void q_ketsu_ball_task(void)
{
    BattleTask *tasks = D_80162978;
    MATRIX m, view;
    BattleDraw d = {q_ketsu_ball_model, 8, 0, 0, 0x20, 0};
    SVECTOR rot;
    QketsuBall *b = (QketsuBall *)&tasks[D_8015169C];
    QketsuSwirl *s;
    short i;

    rot.vx = rot.vz = 0;
    rot.vy = b->frame << 7;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &q_ketsu_ball_scale);
    m.t[0] = b->pos.vx;
    m.t[1] = b->pos.vy;
    m.t[2] = b->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    d.shade = q_ketsu_ball_shade;
    d.clut = (short)(b->frame % 5) * 192;
    q_ketsu_packet = battle_draw_part(&d, D_801517C0->ot, 12, q_ketsu_packet);
    if (D_80062D98)
        return;
    if (b->frame < 20) {
        b->pos.vx += b->vel.vx;
        b->pos.vy += b->vel.vy;
        b->pos.vz += b->vel.vz;
        q_ketsu_ball_shade += 6;
    }
    if (b->frame >= 20 && b->frame < 50) {
        for (i = 0; i < 1; i++) {
            s = (QketsuSwirl *)&D_80162978[battle_task_start(q_ketsu_spark_task)];
            s->pos.vx = b->pos.vx;
            s->pos.vy = b->pos.vy;
            s->pos.vz = b->pos.vz;
            s->angle = rand() & 0xFFF;
            s->radius = 1000;
            s->lift = 1000;
        }
    }
    if (b->frame >= 38 && b->frame < 44 && b->frame % 2 == 0) {
        s = (QketsuSwirl *)&D_80162978[battle_task_start(q_ketsu_orb_task)];
        s->pos.vx = b->pos.vx;
        s->pos.vy = b->pos.vy - 500;
        s->pos.vz = b->pos.vz;
        s->vel.vx = -b->vel.vx << 1;
        s->vel.vy = -b->vel.vy << 1;
        s->vel.vz = -b->vel.vz << 1;
        s->size = 0x100;
        s->radius = s->lift = 0;
        s->shrink = (b->frame - 38) / 2 + 5;
    }
    if (b->frame > 50) {
        q_ketsu_ball_shade -= 6;
        if (!q_ketsu_ball_shade)
            b->state = -1;
    }
    b->frame++;
}

void q_ketsu_target_task(void)
{
    BattleTask *tasks = D_80162978;
    QketsuTarget *t = (QketsuTarget *)&tasks[D_8015169C];
    QketsuBall *b; /* the ball, then each sparkle (only its pos) */
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        b = (QketsuBall *)&tasks[battle_task_start(q_ketsu_ball_task)];
        b->pos.vx = t->pos.vx;
        b->pos.vy = t->pos.vy - 400;
        b->pos.vz = t->pos.vz;
        b->vel.vx = (t->at.vx - b->pos.vx) / 20;
        b->vel.vy = (-(b->pos.vy + 800) + t->at.vy) / 20;
        b->vel.vz = (t->at.vz - b->pos.vz) / 20;
    }
    if (t->frame == 90) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(7, t->attacker, 0x40);
    }
    if (t->frame >= 87 && t->frame < 102) {
        for (i = 0; i < 4; i++) {
            b = (QketsuBall *)&D_80162978[battle_task_start(q_ketsu_glint_task)];
            battle_bone_position(t->attacker, rand() % D_801518E4[t->attacker].bone_count, &b->pos);
            b->pos.vx += rand() % 600 - 300;
            b->pos.vy += rand() % 600 - 300;
            b->pos.vz += rand() % 600 - 300;
        }
    }
    if (++t->frame == 110)
        t->state = -1;
}

void q_ketsu_target(int target, int attacker)
{
    QketsuTarget *t = (QketsuTarget *)&D_80162978[battle_task_start(q_ketsu_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->at);
    t->target = target;
    t->attacker = attacker;
}

void q_ketsu_start(int targets, int attacker)
{
    battle_task_start(q_ketsu_flip_task);
    battle_queue_tim(q_ketsu_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, q_ketsu_target);
    battle_play_effect_at_actor(0x7E, attacker, 0x40);
}
