/* MAGIC/RAISE.BIN: 0x801B0000-0x801B2084, then its texture, models and sprites; packet buffers past the file. Four
 * entries, two effects, each in two colours (the second sets the sprites' palette to 0x7947):
 * - one target at a time (raise_begin, sound 0x17E): sparkles rise round the target, and the effect's model is
 *   lifted and lowered by a hit request; a ring of sparkles spreads instead when there are several targets;
 * - the revival (raise_revive_begin, sound 0x1A7): the scene and the others dim, rings of light rise from the target(s),
 *   glows fall off them, the effect's model is raised and lowered, the hit at frame 60.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_draw_sprite's sprite (battle_scene.c's BattleSprite), its texture corner and size as bytes. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned short tpage, clut;
} BattleSprite;

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A sparkle thrown out and falling back (the ring's), lift the extra rise it loses a sixteenth of each frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz, pad12;
    short scale, pad16;
    short lift;
} RaiseSparkle;

/* A sparkle rising (the single target's), or a glow falling off a ring: rise a frame, slowing. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC, scale;
    short x10; /* a glow's scale / 16, never read */
    short rise;
} RaiseRise;

/* A ring of light rising round the target: turned by angle about x, width across and height up. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle, width;
    short grow, height;
    short shrink;
} RaiseRing;

/* What lifts the effect's model: pos and facing go to the hit request, step the lift a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short facing;
    short padE[3];
    short step;
} RaiseLift;

/* The main tasks: the sparkles' or rings' place, the facing, the spread (width) and the spread's range or the rings'
 * extra glows. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short facing, spread, range;
} RaiseMain;

/* A task's record as any of the above. */
typedef union {
    BattleTask raw;
    RaiseMain main;
    RaiseSparkle sparkle;
    RaiseRise rise;
    RaiseRing ring;
    RaiseLift lift;
} RaiseTask;

/* An actor's look while the scene is dimmed: kept to put back. */
typedef struct {
    short fog, rock;
    unsigned char far[3];
    unsigned char pad7;
} RaiseKept;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
BattleHitRequest *battle_new_hit_request(int kind);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
int rand(void);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's far colour */
extern short D_800F5B74; /* battle_scene.c's eased value: the scene's light */

extern unsigned char raise_texture[]; /* the texture */
extern unsigned char raise_glow_flipbook[]; /* the glow's flipbook */
extern unsigned char raise_ring_model[]; /* the ring's model */
extern unsigned char raise_sections[]; /* the models' sections, handed back to BATTLE.X */
extern BattleSprite raise_ring_sparkle; /* the ring's sparkle */
extern BattleSprite raise_rising_sparkle; /* the rising sparkle */
extern BattleSpriteSet raise_glow; /* the glow */
extern unsigned char raise_packets0[0xC000], raise_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *raise_packet; /* the next free packet */
extern int *raise_flip; /* the flip task's record: ended by a word store */
extern int raise_targets; /* the targets */
extern int raise_target; /* the target, when only one */
extern int raise_attacker; /* the attacker */
extern int raise_colour2; /* the second colour */
extern RaiseKept raise_kept[10]; /* by actor */

void raise_begin(int targets, int attacker);
void raise_revive_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void raise_flip_task(void)
{
    raise_packet = (POLY_FT4 *)(!D_800F8368 ? raise_packets0 : raise_packets1);
    if (D_80162080 < 2)
        *raise_flip = -1;
}

void *raise_start(int targets, int attacker)
{
    raise_colour2 = 0;
    raise_begin(targets, attacker);
    return raise_sections;
}

void *raise_start_revive(int targets, int attacker)
{
    raise_colour2 = 0;
    raise_revive_begin(targets, attacker);
    return raise_sections;
}

void *raise_start_revive2(int targets, int attacker)
{
    raise_colour2 = 1;
    raise_revive_begin(targets, attacker);
    return raise_sections;
}

void *raise_start2(int targets, int attacker)
{
    raise_colour2 = 1;
    raise_begin(targets, attacker);
    return raise_sections;
}

/* A sparkle of the ring: 14 frames of 7 sprites, thrown out, rising and falling back; ends below the floor. */
void raise_ring_sparkle_task(void)
{
    RaiseSparkle *t;

    if (raise_colour2)
        raise_ring_sparkle.clut = 0x7947;
    t = (RaiseSparkle *)&D_80162978[D_8015169C];
    raise_ring_sparkle.u = (t->frame >> 1) << 5;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 4));
    raise_packet = battle_draw_sprite(&raise_ring_sparkle, D_801517C0->ot, 12, raise_packet);
    if (t->frame >= 14)
        t->state = -1;
    if (t->pos.vy > 0)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->vy += t->lift;
    t->lift -= t->lift >> 4;
    t->frame++;
}

/* A rising sparkle: 10 frames through 8 sprites. */
void raise_rising_sparkle_task(void)
{
    RaiseRise *t;

    if (raise_colour2)
        raise_rising_sparkle.clut = 0x7947;
    t = (RaiseRise *)&D_80162978[D_8015169C];
    raise_rising_sparkle.u = (t->frame & 7) * 32;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 4));
    raise_packet = battle_draw_sprite(&raise_rising_sparkle, D_801517C0->ot, 12, raise_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    t->rise -= t->rise >> 3;
    t->frame++;
}

/* Lifts the effect's model by step a frame over frames 2-16 and lowers it over 33-47; the hit at 40. */
void raise_lift_task(void)
{
    RaiseLift *t = (RaiseLift *)&D_80162978[D_8015169C];
    BattleHitRequest *r;
    int i, bit;

    if (t->frame == 1) {
        r = battle_new_hit_request(1);
        *(SVECTOR *)&r->x4 = t->pos;
        r->x10 = t->facing;
    } else if (t->frame == 32)
        battle_new_hit_request(2);
    if (t->frame >= 2 && t->frame <= 16)
        D_801518E4[3].node.pos.vy += t->step;
    if (t->frame >= 33 && t->frame <= 47)
        D_801518E4[3].node.pos.vy -= t->step;
    if (t->frame == 40) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (raise_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 45)
        t->state = -1;
    t->frame++;
}

/* The ring of sparkles for several targets: 16 a frame over frames 18-21, out to spread plus up to 448. */
void raise_ring_task(void)
{
    RaiseMain *t = (RaiseMain *)&D_80162978[D_8015169C];
    RaiseSparkle *n;
    VECTOR dir;
    int i, r, size;

    if (t->frame >= 18 && t->frame <= 21) {
        size = 0x22AA;
        for (i = 0; i < 16; i++) {
            n = (RaiseSparkle *)&D_80162978[battle_task_start(raise_ring_sparkle_task)];
            n->pos = t->pos;
            dir.vx = rand() % 4096 - 2048;
            dir.vy = 0;
            dir.vz = rand() % 4096 - 2048;
            VectorNormal(&dir, &dir);
            r = t->spread + rand() % 448;
            n->vx = n->pos.vx + (r * dir.vx >> 12);
            n->vy = 0;
            n->vz = n->pos.vz + (r * dir.vz >> 12);
            n->vx = (n->vx - n->pos.vx) / 16;
            n->vy = -(rand() % 60 + 250);
            n->vz = (n->vz - n->pos.vz) / 16;
            r = rand() % 3072 + 0xA00;
            n->scale = size * r >> 12;
            n->lift = -n->pos.vy / 24;
        }
    }
    if (t->frame >= 45)
        t->state = -1;
    t->frame++;
}

/* The single target's sparkles: 2 a frame over frames 18-28, within spread of the target, rising. */
void raise_sparkles_task(void)
{
    RaiseMain *t = (RaiseMain *)&D_80162978[D_8015169C];
    RaiseRise *n;
    int i, s, size;

    if (t->frame >= 18 && t->frame <= 28) {
        size = 0x22AA;
        for (i = 0; i < 2;) {
            i++;
            n = (RaiseRise *)&D_80162978[battle_task_start(raise_rising_sparkle_task)];
            s = rand() % 3072 + 0xA00;
            n->pos.vx = t->pos.vx + rand() % t->range - t->spread;
            n->pos.vy = t->pos.vy + rand() % 100 - 300;
            n->pos.vz = t->pos.vz + rand() % t->range - t->spread;
            n->scale = size * s >> 12;
            n->rise = t->spread / 6 + rand() % 100;
        }
    }
    if (t->frame >= 45)
        t->state = -1;
    t->frame++;
}

/* The single-target effect's start: the sparkles round the target (or a ring between several) and the lift. */
void raise_begin_task(void)
{
    BattleTask *tasks;
    RaiseLift *t;
    RaiseMain *n;
    SVECTOR top;
    int i, count, one, s, bit;

    for (i = 0, count = 0; i < 10; i++) {
        bit = 1 << i;
        if (raise_targets & bit) {
            if (++count == 1)
                one = i;
        }
    }
    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (RaiseLift *)&tasks[battle_task_start(raise_lift_task)];
    if (count == 1) {
        battle_bone_position(one, D_801518E4[one].bone[0], &t->pos);
        battle_bone_position(one, D_801518E4[one].bone[10], &top);
        t->pos.vy = top.vy - 448;
        s = D_801518E4[one].size + 224;
        if (s > 950)
            s = 950;
        n = (RaiseMain *)&tasks[battle_task_start(raise_sparkles_task)];
        n->pos = t->pos;
        n->spread = s;
        n->range = s * 2;
    } else {
        battle_targets_middle(raise_targets, &t->pos);
        s = 0xA80;
        t->pos.vy = -0x620;
        n = (RaiseMain *)&tasks[battle_task_start(raise_ring_task)];
        n->pos = t->pos;
        n->spread = s;
    }
    t->pos.vy -= 0x2A0;
    t->facing = (D_801518E4[raise_attacker].node.rot.vy + 0x800) & 0xFFF;
    t->step = 42;
}

void raise_begin(int targets, int attacker)
{
    raise_flip = (int *)&D_80162978[battle_task_start(raise_flip_task)];
    battle_task_start(raise_begin_task);
    raise_targets = targets;
    raise_attacker = attacker;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x17E);
}

/* The revival's lift: half steps over frames 2-15, whole ones from 16; the model comes back with the request. */
void raise_revive_lift_task(void)
{
    RaiseLift *t;
    BattleHitRequest *r;

    if (D_80062D98)
        return;
    t = (RaiseLift *)&D_80162978[D_8015169C];
    if (t->frame == 1) {
        r = battle_new_hit_request(1);
        *(SVECTOR *)&r->x4 = t->pos;
        r->x10 = t->facing;
    } else if (t->frame == 26)
        battle_new_hit_request(2);
    if (t->frame >= 2 && t->frame <= 15)
        D_801518E4[3].node.pos.vy += t->step >> 1;
    else if (t->frame >= 16)
        D_801518E4[3].node.pos.vy += t->step;
    if (t->frame >= 42)
        t->state = -1;
    t->frame++;
}

/* A glow falling off a ring, fading over 16 frames. */
void raise_glow_task(void)
{
    RaiseRise *t = (RaiseRise *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    raise_glow.r = raise_glow.g = raise_glow.b = 0x80 - t->frame * 6;
    raise_packet = battle_draw_sprite_set(&raise_glow, D_801517C0->ot, 12, raise_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    if (t->scale < 0)
        t->scale = 0;
    t->rise -= t->rise >> 4;
    t->frame++;
}

/* A ring of light: widening, flattening, fading after 2 frames, 10 in all. */
void raise_light_ring_task(void)
{
    RaiseRing *t = (RaiseRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;

    rot.vx = t->angle;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->width;
    scale.vy = t->height;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = (BattleDraw *)0x1F800000; /* the ring's draw, built in the scratchpad */
    d->model = raise_ring_model;
    d->flags = 8;
    d->uv = 0;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= 2)
        d->shade = 0x80 - (t->frame - 2) * 16;
    else
        d->shade = 0x80;
    raise_packet = (POLY_FT4 *)battle_draw_part(d, D_801517C0->ot, 12, (unsigned int *)raise_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    t->width += t->grow;
    t->height -= t->shrink;
    if (t->height < 0)
        t->height = 0;
    t->shrink -= t->shrink >> 4;
    t->frame++;
}

/* Dims the scene to black over 10 frames and the targets' fog away over 38-56, then all back from 67; the actors'
 * looks are kept at the start and put back at 75. */
void raise_dim_task(void);

#ifdef NON_MATCHING
/* Loops: the game's 9-to-0 loop keeps only the actor's offset (its counter eliminated) and needs no stack slot;
 * this C keeps the counter, spills a slot and swaps the save loop's registers (a dozen loop forms tried). */
void raise_dim_task(void)
{
    RaiseMain *t;
    int i, v, bit;

    if (D_80062D98)
        return;
    t = (RaiseMain *)&D_80162978[D_8015169C];
    if (!t->frame) {
        for (i = 0; i < 10; i++) {
            raise_kept[i].fog = D_801518E4[i].x14;
            raise_kept[i].rock = D_801518E4[i].x24;
            raise_kept[i].far[0] = D_801518E4[i].far[0];
            raise_kept[i].far[1] = D_801518E4[i].far[1];
            raise_kept[i].far[2] = D_801518E4[i].far[2];
            D_801518E4[i].flags25 |= 1;
            D_801518E4[i].x14 = 0;
            D_801518E4[i].far[0] = D_801518E4[i].far[1] = D_801518E4[i].far[2] = 0;
        }
    }
    if (t->frame < 10) {
        v = t->frame * 409;
        for (i = 9; i >= 0; i--)
            D_801518E4[i].x14 = v;
    } else if (t->frame >= 67) {
        v = 0x1000 - ((t->frame - 67) << 9);
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (!(raise_targets & bit))
                D_801518E4[i].x14 = v;
        }
    }
    if (t->frame >= 38 && t->frame <= 56) {
        v = 0x1000 - (t->frame - 38) * 227;
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (raise_targets & bit)
                D_801518E4[i].x14 = v;
        }
    }
    if (t->frame < 10) {
        D_800F5B72 = D_800F5B71 = D_800F5B70 = 0;
        D_800F5B74 = t->frame * 409;
    } else if (t->frame >= 67)
        D_800F5B74 = 0x1000 - ((t->frame - 67) << 9);
    else
        D_800F5B74 = 0x1000;
    if (t->frame >= 75) {
        for (i = 0; i < 10; i++) {
            D_801518E4[i].flags25 &= ~1;
            D_801518E4[i].x14 = raise_kept[i].fog;
            D_801518E4[i].x24 = raise_kept[i].rock;
            D_801518E4[i].far[0] = raise_kept[i].far[0];
            D_801518E4[i].far[1] = raise_kept[i].far[1];
            D_801518E4[i].far[2] = raise_kept[i].far[2];
        }
        D_800F5B74 = 0;
        t->state = -1;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/raise/nonmatchings/raise", raise_dim_task);
#endif

/* The revival at its place: a ring every 3 frames over 10-32, glows off them over 24-38, the lift at 28, the hit at
 * 60. */
void raise_revive_task(void)
{
    RaiseTask *n;
    RaiseMain *t;
    int i, count, s, range, bit;

    if (D_80062D98)
        return;
    n = (RaiseTask *)D_80162978;
    t = &n[D_8015169C].main;
    if (t->frame >= 10 && t->frame <= 32 && !(t->frame % 3)) {
        i = (t->spread << 12) / 700;
        n = &n[battle_task_start(raise_light_ring_task)];
        n->ring.pos = t->pos;
        n->ring.angle = 0x800;
        n->ring.width = i >> 1;
        n->ring.grow = i / 8;
        n->ring.height = i / 3 * 2;
        n->ring.shrink = n->ring.height / 8;
    }
    if (t->frame >= 24 && t->frame <= 38) {
        s = t->spread;
        range = s * 2;
        count = t->range + 4;
        for (i = 0; i < count;) {
            i++;
            n = (RaiseTask *)&D_80162978[battle_task_start(raise_glow_task)];
            n->rise.pos = t->pos;
            n->rise.pos.vx += rand() % range - s;
            n->rise.pos.vy -= rand() % 233;
            n->rise.pos.vz += rand() % range - s;
            n->rise.scale = 0x555;
            n->rise.scale = n->rise.scale * (rand() % 3072 + 0x800) >> 12;
            n->rise.x10 = n->rise.scale >> 4;
            n->rise.rise = -(rand() % 120 + 100);
        }
    }
    if (t->frame == 28) {
        n = (RaiseTask *)&D_80162978[battle_task_start(raise_revive_lift_task)];
        n->lift.pos = t->pos;
        n->lift.facing = t->facing;
        n->lift.step = -80;
    }
    if (t->frame == 60) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (raise_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 75)
        t->state = -1;
    t->frame++;
}

/* The second colour's: the rings flat, the glows rising, the model lowered from above. */
void raise_revive2_task(void)
{
    RaiseTask *n;
    RaiseMain *t;
    int i, count, s, range, bit;

    if (D_80062D98)
        return;
    n = (RaiseTask *)D_80162978;
    t = &n[D_8015169C].main;
    if (t->frame >= 10 && t->frame <= 32 && !(t->frame % 3)) {
        i = (t->spread << 12) / 700;
        n = &n[battle_task_start(raise_light_ring_task)];
        n->ring.pos = t->pos;
        n->ring.angle = 0;
        n->ring.width = i >> 1;
        n->ring.grow = i / 8;
        n->ring.height = i / 3 * 2;
        n->ring.shrink = n->ring.height / 8;
    }
    if (t->frame >= 24 && t->frame <= 38) {
        s = t->spread;
        range = s * 2;
        count = t->range + 4;
        for (i = 0; i < count;) {
            i++;
            n = (RaiseTask *)&D_80162978[battle_task_start(raise_glow_task)];
            n->rise.pos = t->pos;
            n->rise.pos.vx += rand() % range - s;
            n->rise.pos.vy += rand() % 233 + 100;
            n->rise.pos.vz += rand() % range - s;
            n->rise.scale = 0x555;
            n->rise.scale = n->rise.scale * (rand() % 3072 + 0x800) >> 12;
            n->rise.x10 = n->rise.scale >> 4;
            n->rise.rise = rand() % 100 + 90;
        }
    }
    if (t->frame == 28) {
        n = (RaiseTask *)&D_80162978[battle_task_start(raise_revive_lift_task)];
        n->lift.pos = t->pos;
        n->lift.pos.vy += 0x200;
        n->lift.facing = t->facing;
        n->lift.step = 60;
    }
    if (t->frame == 60) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (raise_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 75)
        t->state = -1;
    t->frame++;
}

/* The revival's start: at the one target (from above in the second colour) or between several, then the dimming. */
void raise_revive_begin_task(void)
{
    BattleTask *tasks;
    RaiseMain *t;
    int i, count, bit;

    for (i = 0, count = 0; i < 10; i++) {
        bit = 1 << i;
        if (raise_targets & bit) {
            if (++count == 1)
                raise_target = i;
        }
    }
    tasks = D_80162978;
    D_80162978[D_8015169C].t.state = -1;
    if (count == 1) {
        if (raise_colour2) {
            t = (RaiseMain *)&tasks[battle_task_start(raise_revive2_task)];
            battle_bone_position(raise_target, D_801518E4[raise_target].bone[0], &t->pos);
            t->pos.vy = D_801518E4[raise_target].node.pos.vy - 0xA00;
            battle_sound(0x20, battle_pan_of_targets(raise_targets), 0x1A7);
        } else {
            t = (RaiseMain *)&tasks[battle_task_start(raise_revive_task)];
            battle_bone_position(raise_target, D_801518E4[raise_target].bone[0], &t->pos);
            t->pos.vy = D_801518E4[raise_target].node.pos.vy;
            battle_sound(0x20, battle_pan_of_targets(raise_targets), 0x1A7);
        }
        t->facing = D_801518E4[raise_target].node.rot.vy;
        t->spread = 700;
        t->range = 0;
    } else {
        t = (RaiseMain *)&tasks[battle_task_start(raise_revive_task)];
        battle_targets_middle(raise_targets, &t->pos);
        t->pos.vy = D_801518E4[raise_attacker].node.pos.vy;
        t->facing = D_801518E4[raise_attacker].node.rot.vy;
        t->spread = 0x578;
        t->range = 1;
        battle_sound(0x20, battle_pan_of_targets(raise_targets), 0x1A7);
    }
    battle_task_start(raise_dim_task);
}

void raise_revive_begin(int targets, int attacker)
{
    raise_flip = (int *)&D_80162978[battle_task_start(raise_flip_task)];
    battle_queue_tim(raise_texture, 0, 0, 0);
    battle_task_start(raise_revive_begin_task);
    raise_targets = targets;
    raise_attacker = attacker;
}
