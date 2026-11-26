/* MAGIC/ERAVE.BIN: 0x801B0000-0x801B22F8, then its texture, models, sprites, tables, dust pools and packet buffers to
 * 0x801EC330. Five hits over 135 frames while the scene flashes red: the attacker steps up to each target in turn
 * (moving its model), and each hit throws dust from the attacker's bone 10, with sparks from the third, a ring and
 * falling rocks and a camera shake from the fourth; then it steps back home. The attacker's bone sprites and sounds
 * play from tables. The line and plane helpers are left from shared code (two of them are used). GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The main task: pos is the attacker's bone 10 when a sound plays; then the next bone sprite and sound, the target
 * of the hit, the hit. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[4];
    short sprite, sound;
    short target, hit;
} EraveMain;

/* A hit's task and its dust: hit is the hit's number (the dust's pool), damage the hit's damage (-1 a miss; the
 * dust's kind, big when above 0). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[6];
    short hit, damage;
} EraveHit;

/* A spark flying out along dir (its pos.pad the speed), stretching. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    VECTOR dir;
    short width, length;
} EraveSpark;

/* The ring on the ground, turning and shrinking. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle, spin;
    short scale, shrink;
} EraveRing;

/* A rock thrown up, turning about x and z. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C, vy;
    short pad10[2];
    short rx, spin_x;
    short rz, spin_z;
    short scale, model;
} EraveRock;

/* What a hit starts. */
typedef union {
    EraveHit hit;
    EraveSpark spark;
    EraveRing ring;
    EraveRock rock;
} EraveChild;

/* A puff of dust (a pool's entry), sinking faster each frame. */
typedef struct {
    short on, frame;
    SVECTOR pos;
    short vx, vy, vz, fall;
    short pad14, scale;
} EraveDust;

void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char r, unsigned char g, unsigned char b);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_start_bone_sprites(int actor);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
void RotMatrix(SVECTOR *r, MATRIX *m);

/* battle_scene.c's BattleTaskInit: by hit, x0 the damage shown. */
typedef struct {
    unsigned short x0, x2;
    short x4, x6;
    unsigned short x8;
    short xA;
} BattleTaskInit;
extern BattleTaskInit D_800F99EC[];
extern unsigned char D_801517F0[]; /* by hit: the actor */

extern unsigned char erave_texture[]; /* the texture */
extern unsigned char erave_ring_model[]; /* the ring's model */
extern unsigned char erave_sections[]; /* the models' sections, handed back to BATTLE.X */
extern VECTOR erave_up;          /* up */
extern void *erave_rock_models[4];        /* the rocks' models */
extern BattleSpriteSet erave_dust; /* a puff of dust */
extern BattleSpriteSet erave_spark; /* a spark */
extern int erave_step_frames[5];          /* by hit: the frame the attacker steps up to its target */
extern int erave_hit_frames[5];          /* by hit: the frame it lands */
extern int erave_sprite_frames[];           /* the frames of the attacker's bone sprites, -1 ends */
extern int erave_sound_frames[];           /* the frames of the sounds */
extern int erave_sounds[];           /* and the sounds */
extern unsigned char erave_packets0[0xC000], erave_packets1[0xC000]; /* the packets of the two frames */
extern void *erave_packet;           /* the next free packet */
extern int *erave_flip;            /* the flip task's record: ended by a word store */
extern int erave_targets;             /* the targets */
extern int erave_attacker;             /* the attacker */
extern EraveDust erave_dust_pools[5][100]; /* the dust, a pool by hit */
extern SVECTOR erave_drawn_at;         /* where the attacker is drawn */
extern SVECTOR erave_step_to;         /* where it steps to; pad its facing there */
extern SVECTOR erave_step;         /* its step a frame (x, z) */
extern SVECTOR erave_home;         /* its home place */
extern SVECTOR erave_home_rot;         /* and turn */

void erave_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void erave_flip_task(void)
{
    erave_packet = !D_800F8368 ? erave_packets0 : erave_packets1;
    if (D_80162080 < 2)
        *erave_flip = -1;
}

void *erave_start(int targets, int attacker)
{
    erave_begin(targets, attacker);
    return erave_sections;
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int erave_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis. */
void erave_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Register allocation only, as in BRIZAG2.BIN's twin: x and the constant 0x1000 swap t4 and t5. */
void erave_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/erave/nonmatchings/erave", erave_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n; nothing here calls it. */
void erave_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is; nothing here calls it. */
short erave_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

/* A hit's dust: draws and moves its pool's puffs; for 2 frames throws 12 new ones a frame (wider and bigger when the
 * hit did damage); 20 frames. */
void erave_dust_task(void);

#ifdef NON_MATCHING
/* Registers only: the game keeps the new puff in s1 and its speed in s2, this C the other way round (a dozen forms tried). */
void erave_dust_task(void)
{
    EraveHit *t = (EraveHit *)&D_80162978[D_8015169C];
    EraveDust *pool = erave_dust_pools[t->hit];
    EraveDust *p;
    int n, i, k, a, speed;
    int base; /* the puffs' size */

    for (n = 0; n < 100; n++) {
        if (!pool[n].on)
            continue;
        erave_dust.r = erave_dust.g = erave_dust.b = 0x80 - (unsigned char)pool[n].frame * 8;
        battle_place_scaled(&pool[n].pos, pool[n].scale, -(pool[n].scale >> 3));
        erave_packet = battle_draw_sprite_set(&erave_dust, D_801517C0->ot, 12, erave_packet);
        if (D_80062D98)
            continue;
        pool[n].pos.vx += pool[n].vx;
        pool[n].pos.vy += pool[n].vy;
        pool[n].pos.vz += pool[n].vz;
        pool[n].vy += pool[n].fall;
        pool[n].fall += pool[n].fall >> 4;
        pool[n].scale -= 0x40;
        if (pool[n].pos.vy > 0 || pool[n].frame >= 15)
            pool[n].on = 0;
        pool[n].frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 20)
        t->state = -1;
    if (t->frame < 2) {
        base = 0x1800;
        i = 0;
        for (k = 0; k < 12; k++) {
            for (i = 0; i < 100; i++) {
                if (!pool[i].on)
                    break;
            }
            if (i >= 100)
                break;
            p = &pool[i];
            p->on = 1;
            p->frame = 0;
            p->pos.vx = t->pos.vx + rand() % 200 - 100;
            p->pos.vy = t->pos.vy + rand() % 200 - 100;
            p->pos.vz = t->pos.vz + rand() % 200 - 100;
            if (t->damage > 0) {
                a = rand() % 4096;
                speed = rand() % 190 + 140;
                p->vx = -(rsin(a) * speed >> 12);
                p->vy = -(rand() % 270 + 120);
                p->vz = rcos(a) * speed >> 12;
                p->fall = rand() % 20 + 16;
                a = rand() % 2304 + 0x600 - t->frame * 512;
            } else {
                a = rand() % 4096;
                speed = rand() % 90 + 70;
                p->vx = -(rsin(a) * speed >> 12);
                p->vy = -(rand() % 140 + 60);
                p->vz = rcos(a) * speed >> 12;
                p->fall = rand() % 10 + 8;
                a = rand() % 1792 + 0x400 - t->frame * 384;
            }
            p->scale = base * a >> 12;
        }
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/erave/nonmatchings/erave", erave_dust_task);
#endif

/* A spark flying out from the hit, slowing and stretching, 15 frames. */
void erave_spark_task(void)
{
    EraveSpark *t = (EraveSpark *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale, dir, axis;

    dir = t->dir;
    erave_axis_matrix(erave_turn_between(&erave_up, &dir, &axis), &m, &axis);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->width;
    scale.vy = t->length;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    erave_spark.frame = t->frame;
    erave_packet = battle_draw_sprite_set(&erave_spark, D_801517C0->ot, 12, erave_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->pos.pad * dir.vx >> 12;
    t->pos.vy += t->pos.pad * dir.vy >> 12;
    t->pos.vz += t->pos.pad * dir.vz >> 12;
    t->pos.pad -= t->pos.pad >> 4;
    t->length += t->length >> 4;
    t->frame++;
}

/* The ring on the ground at the hit: turning, its spin and shrink slowing; 8 frames or until it's gone. */
void erave_ring_task(void)
{
    EraveRing *t = (EraveRing *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000;
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = 0;
    r.vy = t->angle;
    r.vz = 0;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = erave_ring_model;
    d->flags = 0x28;
    d->shade = 0x80;
    d->uv = 0;
    d->tpage = 0x20;
    d->clut = 0;
    erave_packet = battle_draw_part(d, D_801517C0->ot, 12, erave_packet);
    if (t->frame >= 8)
        t->state = -1;
    if (D_80062D98)
        return;
    t->angle += t->spin;
    t->spin -= t->spin >> 5;
    t->scale -= t->shrink;
    t->shrink -= t->shrink >> 4;
    if (t->scale < 0)
        t->state = -1;
    t->frame++;
}

/* A rock thrown up from the hit, turning, falling ever faster; fading from frame 10, 16 frames. */
void erave_rock_task(void)
{
    EraveRock *t = (EraveRock *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000;
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = t->rx;
    r.vy = 0;
    r.vz = t->rz;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = erave_rock_models[t->model];
    d->flags = 0;
    d->shade = 0x80;
    d->uv = 0;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= 10) {
        d->flags = 8;
        d->shade = 0x80 - (t->frame - 10) * 21;
    }
    erave_packet = battle_draw_part(d, D_801517C0->ot, 12, erave_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->vy;
    t->vy += t->vy / 7;
    t->rx += t->spin_x;
    t->rz += t->spin_z;
    t->frame++;
}

/* A hit: its dust; sparks from the third hit; a ring, rocks and a camera shake from the fourth. */
void erave_hit_task(void);

#ifdef NON_MATCHING
/* The game keeps the sparks's 0x2580 and the rocks' size dividend in registers, recomputes the rocks' size by 600 each time and adds 70 and 16 after the products; this C folds them (4 instructions short). */
void erave_hit_task(void)
{
    EraveHit *t = (EraveHit *)&D_80162978[D_8015169C];
    EraveChild *n;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (EraveChild *)&D_80162978[battle_task_start(erave_dust_task)];
        n->hit.pos = t->pos;
        n->hit.hit = t->hit;
        n->hit.damage = t->hit ? t->damage : -1;
    }
    if (t->damage < 0) {
        t->state = -1;
        return;
    }
    if (t->frame == 1 && t->hit >= 2) {
        for (i = 0; i < 12; i++) {
            n = (EraveChild *)&D_80162978[battle_task_start(erave_spark_task)];
            n->spark.pos = t->pos;
            n->spark.pos.pad = rand() % 280 + 68;
            n->spark.dir.vx = rand() % 4096 - 0x800;
            n->spark.dir.vy = rand() % 4096 - 0x800;
            n->spark.dir.vz = rand() % 4096 - 0x800;
            VectorNormal(&n->spark.dir, &n->spark.dir);
            n->spark.width = n->spark.length = (rand() % 1536 + 0xA00) * 0x2580 >> 12;
        }
    }
    if (!t->frame) {
        if (t->hit >= 3) {
            n = (EraveChild *)&D_80162978[battle_task_start(erave_ring_task)];
            n->ring.pos = t->pos;
            n->ring.pos.vy = 0;
            n->ring.angle = rand() % 4096;
            n->ring.spin = rand() % 220 + 240;
            n->ring.scale = (((t->hit - 2) * 200 + 1300) << 12) / 1000;
            n->ring.shrink = n->ring.scale / 7;
        }
        if (!t->frame && t->hit >= 3) {
            for (i = 0; i < t->hit + 8; i++) {
                n = (EraveChild *)&D_80162978[battle_task_start(erave_rock_task)];
                n->rock.pos.vx = t->pos.vx + rand() % 1800 - 900;
                n->rock.pos.vy = -(rand() % 780 + ((t->hit - 2) * 30 + 70));
                n->rock.pos.vz = t->pos.vz + rand() % 1800 - 900;
                n->rock.vy = -(rand() % 98 + ((t->hit - 2) * 10 + 16));
                n->rock.rx = n->rock.rz = rand() % 4096;
                n->rock.spin_x = rand() % 72 + 96;
                n->rock.spin_z = rand() % 128 + 74;
                n->rock.scale = (((t->hit << 4) + 200) << 12) / 600 * (rand() % 2560 + 0x500) >> 12;
                n->rock.model = rand() % 4;
            }
        }
    }
    if (t->frame >= 0 && t->frame < 3 && t->hit >= 3)
        D_800FA63C.pos.vy = ((t->frame + 1) & 1) * 140;
    if (t->frame >= 3) {
        D_800FA63C.pos.vy = 0;
        t->state = -1;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/erave/nonmatchings/erave", erave_hit_task);
#endif

/* Puts erave_step_to in front of the hit's actor, between it and the attacker; returns the actor. */
int erave_step_in_front(int hit)
{
    int actor = D_801517F0[hit];
    int r, a;

    battle_bone_position(actor, D_801518E4[actor].bone[0], &erave_step_to);
    r = (D_801518E4[erave_attacker].size * D_801518E4[erave_attacker].scale >> 12) +
        (D_801518E4[actor].size * D_801518E4[actor].scale >> 12);
    a = D_801518E4[actor].home_facing;
    erave_step_to.vx += rsin(a) * r >> 12;
    erave_step_to.vz -= rcos(a) * r >> 12;
    erave_step_to.pad = a + 0x800;
    return actor;
}

/* The same, on the line from the attacker to the actor. */
int erave_step_toward(int hit)
{
    int actor = D_801517F0[hit];
    int r, a, b;

    battle_bone_position(actor, D_801518E4[actor].bone[0], &erave_step_to);
    r = (D_801518E4[erave_attacker].size * D_801518E4[erave_attacker].scale >> 12) +
        (D_801518E4[actor].size * D_801518E4[actor].scale >> 12);
    a = ratan2(D_801518E4[actor].node.pos.vx - D_801518E4[erave_attacker].node.pos.vx,
               D_801518E4[actor].node.pos.vz - D_801518E4[erave_attacker].node.pos.vz);
    b = 0x800 - a;
    erave_step_to.vx -= rsin(b) * r >> 12;
    erave_step_to.vz += rcos(b) * r >> 12;
    erave_step_to.pad = a + 0x800;
    return actor;
}

/* The run, 135 frames: the red flash up over 16 frames and down from 119; the attacker steps up to the first target
 * (frames 15-23), from target to target as the table says, and home (114-125); five hits; the bone sprites and
 * sounds by their tables. */
void erave_main_task(void)
{
    EraveMain *t = (EraveMain *)&D_80162978[D_8015169C];
    EraveHit *n;
    BattleHitRequest *r;
    VECTOR v;
    unsigned char c; /* the flash's red */

    if (t->frame <= 0)
        c = 0;
    else if (t->frame < 17)
        c = t->frame * 3;
    else if (t->frame >= 119)
        c = 0x30 - (t->frame - 119) * 3;
    else
        c = 0x30;
    D_80163C74 = battle_flash_view(c, 0, 0);
    if (D_80062D98)
        return;
    if (!t->frame) {
        erave_home = D_801518E4[erave_attacker].node.pos;
        erave_drawn_at = erave_home;
        erave_home_rot = D_801518E4[erave_attacker].node.rot;
        t->target = erave_step_toward(t->hit);
        D_801518E4[erave_attacker].node.rot.vy = erave_step_to.pad;
    } else if (t->frame >= 15 && t->frame < 21) {
        if (t->frame == 15) {
            v.vx = erave_step_to.vx - erave_drawn_at.vx;
            v.vy = 0;
            v.vz = erave_step_to.vz - erave_drawn_at.vz;
            VectorNormal(&v, &v);
            erave_step.vx = (unsigned)(v.vx * 25) >> 11;
            erave_step.vz = (unsigned)(v.vz * 25) >> 11;
        }
        erave_drawn_at.vx += erave_step.vx;
        erave_drawn_at.vz += erave_step.vz;
    } else if (t->frame >= 21 && t->frame < 24) {
        if (t->frame == 21) {
            erave_step.vx = (erave_step_to.vx - erave_drawn_at.vx) / 3;
            erave_step.vz = (erave_step_to.vz - erave_drawn_at.vz) / 3;
        }
        erave_drawn_at.vx += erave_step.vx;
        erave_drawn_at.vz += erave_step.vz;
    } else if (t->frame >= 114 && t->frame < 122) {
        if (t->frame == 114) {
            erave_step.vx = (erave_home.vx - erave_drawn_at.vx) / 8;
            erave_step.vz = (erave_home.vz - erave_drawn_at.vz) / 8;
        }
        erave_drawn_at.vx += erave_step.vx;
        erave_drawn_at.vz += erave_step.vz;
    } else if (t->frame >= 122 && t->frame < 126) {
        erave_drawn_at = erave_home;
    }
    if (t->frame == erave_step_frames[t->hit] && t->hit < 5) {
        t->target = erave_step_in_front(t->hit);
        erave_drawn_at.vx = erave_step_to.vx;
        erave_drawn_at.vz = erave_step_to.vz;
        D_801518E4[erave_attacker].node.rot.vy = erave_step_to.pad;
    }
    if (t->frame == erave_hit_frames[t->hit] && t->hit < 5) {
        r = battle_new_hit_request(10);
        r->actor = t->target;
        r->x10 = t->hit;
        n = (EraveHit *)&D_80162978[battle_task_start(erave_hit_task)];
        battle_bone_position(erave_attacker, D_801518E4[erave_attacker].bone[10], &n->pos);
        n->hit = t->hit;
        n->damage = D_800F99EC[t->hit].x0;
        t->hit++;
    }
    if (t->frame == erave_sprite_frames[t->sprite]) {
        battle_start_bone_sprites(erave_attacker);
        t->sprite++;
    }
    if (t->frame == erave_sound_frames[t->sound]) {
        battle_bone_position(erave_attacker, D_801518E4[erave_attacker].bone[10], &t->pos);
        battle_sound(0x20, battle_pan_of(&t->pos), erave_sounds[t->sound]);
        t->sound++;
    }
    D_801518E4[erave_attacker].node.pos = erave_drawn_at;
    if (t->frame >= 135) {
        D_801518E4[erave_attacker].node.pos = erave_home;
        t->state = -1;
    }
    t->frame++;
}

void erave_begin_task(void)
{
    BattleTask *tasks = D_80162978;
    EraveMain *t;

    D_80162978[D_8015169C].t.state = -1;
    t = (EraveMain *)&tasks[battle_task_start(erave_main_task)];
    t->sprite = 0;
    t->sound = 0;
    t->hit = 0;
}

void erave_begin(int targets, int attacker)
{
    erave_flip = (int *)&D_80162978[battle_task_start(erave_flip_task)];
    battle_queue_tim(erave_texture, 0, 0, 0);
    battle_task_start(erave_begin_task);
    erave_targets = targets;
    erave_attacker = attacker;
}
