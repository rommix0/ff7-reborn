/* MAGIC/MOD.BIN: 0x801B0000-0x801B13BC, then its models, sprites and textures (the packet buffers included, zeroed,
 * to 0x801D23B4). For each target, 4 frames apart: at frame 10 a serpent (a head and 14 body segments along a trail
 * of its last 16 places) flies from the attacker's bone 0 to the target, weaving and shedding sparks, then rears up
 * and fades; where it lands a model grows and 32 sprites circle out, the fog going grey, and twice motes rise round
 * the attacker. The hit 20 frames after it lands; sounds 0x69, 0x241, 0x1F and 8. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div (its divide by a variable checks), -G0. */

#include "magic.h"

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns, the effect's models. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char rgbc[4];
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int battle_pan_of(SVECTOR *v);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);

/* A target's task: from the attacker's bone 0 to the target; the serpent lands at frame end - 10. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[3];
    short end;
    short target, attacker;
} ModTarget;

/* A sprite, a model or the serpent at pos. The serpent flies by vel for its first time frames, weaving by size; a
 * sprite plays the sprite file kind, a circling one at angle and distance (and grey) size. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle, kind, size, time;
} ModSprite;

extern BattleSections mod_models; /* the models */
extern unsigned char mod_texture[]; /* the texture */
extern short mod_trail_head; /* the trail's head */
extern BattleSpriteSet mod_mote; /* a mote or a spark */
extern unsigned char *mod_mote_files[3]; /* its sprite files: the frame count at +4 */
extern BattleDraw mod_serpent_draw; /* the serpent */
extern void *mod_serpent_body[14]; /* its body segments */
extern void *mod_serpent_head[4]; /* its head */
extern void *mod_serpent_jaw[3]; /* its jaw, a frame each */
extern short mod_serpent_fade; /* its fade, up to 16 */
extern short mod_serpent_sizes[14]; /* its segments' sizes */
extern BattleDraw mod_landing_draw; /* the model where it lands */
extern SVECTOR mod_landing_rot; /* that model's turn */
extern BattleSpriteSet mod_circle; /* a circling sprite */
extern unsigned char *mod_circle_files[2]; /* its sprite files */
extern SVECTOR mod_trail[16]; /* the serpent's trail */
extern unsigned char mod_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *mod_packet; /* the next free packet */

void mod_motes_task(void);
void mod_target(int target, int attacker);
void mod_begin(int targets, int attacker);

BattleSections *mod_start(int targets, int attacker)
{
    mod_begin(targets, attacker);
    return &mod_models;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void mod_flip_task(void)
{
    ModTarget *t = (ModTarget *)&D_80162978[D_8015169C];

    mod_packet = mod_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void mod_mote_task(void)
{
    ModSprite *t = (ModSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    mod_mote.frame = t->frame;
    mod_mote.data = mod_mote_files[t->kind];
    mod_packet = battle_draw_sprite_set(&mod_mote, D_801517C0->ot, 12, mod_packet);
    if (D_80062D98)
        return;
    if (t->kind == 2)
        t->pos.vy -= 100;
    if (++t->frame == ((int *)mod_mote_files[t->kind])[1])
        t->state = -1;
}

/* The serpent: drawn once it's in sight (frame 15), its head at the trail's newest place. */
void mod_serpent_task(void)
{
    ModSprite *t = (ModSprite *)&D_80162978[D_8015169C];
    ModSprite *n;
    MATRIX m, cm;
    SVECTOR from, to, dir;
    VECTOR scale;
    SVECTOR *a, *b, *at;
    short i, j, r;

    if (t->frame >= 15) {
        for (i = 0; i < 14; i++) {
            a = &mod_trail[(mod_trail_head + i + 1) & 15];
            from.vx = a->vx;
            from.vy = a->vy;
            from.vz = a->vz;
            b = &mod_trail[(mod_trail_head + i + 2) & 15];
            to.vx = b->vx;
            to.vy = b->vy;
            to.vz = b->vz;
            dir.vx = to.vx - from.vx;
            dir.vy = to.vy - from.vy;
            dir.vz = to.vz - from.vz;
            battle_look_matrix(&dir, &m);
            scale.vx = scale.vy = scale.vz = mod_serpent_sizes[i];
            ScaleMatrix(&m, &scale);
            m.t[0] = from.vx;
            m.t[1] = from.vy;
            m.t[2] = from.vz;
            CompMatrix(&D_800FA63C.m, &m, &cm);
            SetRotMatrix(&cm);
            SetTransMatrix(&cm);
            SetFarColor(0, 0, 0);
            mod_serpent_draw.shade = 0x1000 - mod_serpent_fade * 256;
            mod_serpent_draw.flags = mod_serpent_fade != 16 ? 0x88 : 0x80;
            if (!i) {
                for (j = 0; j < 4; j++) {
                    mod_serpent_draw.model = mod_serpent_head[j];
                    mod_packet = battle_draw_part(&mod_serpent_draw, D_801517C0->ot, 12, mod_packet);
                }
                mod_serpent_draw.model = mod_serpent_jaw[t->frame % 3];
                mod_packet = battle_draw_part(&mod_serpent_draw, D_801517C0->ot, 12, mod_packet);
            } else {
                mod_serpent_draw.model = mod_serpent_body[i];
                mod_packet = battle_draw_part(&mod_serpent_draw, D_801517C0->ot, 12, mod_packet);
            }
        }
    }
    if (D_80062D98)
        return;
    if (t->frame < t->time) {
        t->pos.vx += t->vel.vx;
        t->pos.vz += t->vel.vz;
        t->pos.vy += rsin(t->frame * 400) * 120 >> 12;
    } else {
        if (t->size != 800)
            t->size += 80;
        t->pos.vy += (rsin(t->frame << 9) * 50 >> 12) - 100;
    }
    if (t->time + 5 < t->frame) {
        r = rand() % 14 + 1;
        n = (ModSprite *)&D_80162978[battle_task_start(mod_mote_task)];
        at = &mod_trail[(mod_trail_head + r) & 15];
        n->pos.vx = at->vx;
        n->pos.vy = at->vy;
        n->pos.vz = at->vz;
        n->pos.vx += rand() % 1000 - 500;
        n->pos.vy += rand() % 1000 - 500;
        n->pos.vz += rand() % 1000 - 500;
        n->kind = 2;
    }
    mod_trail[mod_trail_head].vx = t->pos.vx + (rsin(t->frame << 8) * t->size >> 12);
    mod_trail[mod_trail_head].vz = t->pos.vz + (rcos(t->frame << 8) * t->size >> 12);
    mod_trail[mod_trail_head].vy = t->pos.vy;
    mod_trail_head = (mod_trail_head - 1) & 15;
    if (t->frame >= 24 && t->frame <= 39)
        mod_serpent_fade++;
    if (t->time + 50 < t->frame) {
        if (!--mod_serpent_fade)
            t->state = -1;
    }
    t->frame++;
}

/* The model where the serpent lands: growing for 16 frames, shrinking from 45, gone at 60. */
void mod_landing_task(void)
{
    ModSprite *t = (ModSprite *)&D_80162978[D_8015169C];
    VECTOR scale;
    MATRIX m, unused, cm;

    RotMatrix(&mod_landing_rot, &m);
    scale.vx = scale.vy = scale.vz = t->size * 80;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    mod_packet = battle_draw_part(&mod_landing_draw, D_801517C0->ot, 12, mod_packet);
    if (D_80062D98)
        return;
    t->time++;
    if (t->frame < 16)
        t->size += 8;
    if (t->frame >= 45)
        t->size -= 8;
    if (++t->frame == 60)
        t->state = -1;
}

/* A sprite circling out from pos as it grows: size is its distance /8 and its grey. */
void mod_circle_task(void)
{
    ModSprite *t = (ModSprite *)&D_80162978[D_8015169C];
    SVECTOR v;

    v.vx = t->pos.vx + (rsin(t->angle) * t->size * 8 >> 12);
    v.vz = t->pos.vz + (rcos(t->angle) * t->size * 8 >> 12);
    v.vy = 0;
    battle_place_scaled(&v, 0x3000, 0);
    mod_circle.frame = t->time % 4;
    mod_circle.data = mod_circle_files[t->kind];
    mod_circle.rgbc[0] = mod_circle.rgbc[1] = mod_circle.rgbc[2] = t->size;
    mod_packet = battle_draw_sprite_set(&mod_circle, D_801517C0->ot, 12, mod_packet);
    if (D_80062D98)
        return;
    t->time++;
    if (t->frame < 16)
        t->size += 8;
    if (t->frame >= 45)
        t->size -= 8;
    if (++t->frame == 60)
        t->state = -1;
}

/* For 30 frames two motes a frame rise round pos, the ring climbing 30 a frame. */
#ifdef NON_MATCHING
/* One register: the game adds the random part into its own register, this C into the height's (a dozen orders and
 * groupings of the sum tried). */
void mod_motes_task(void)
{
    ModSprite *t = (ModSprite *)&D_80162978[D_8015169C];
    ModSprite *n;
    short i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        a = rand() % 4096;
        n = (ModSprite *)&D_80162978[battle_task_start(mod_mote_task)];
        n->pos.vx = t->pos.vx + (rsin(a) * 400 >> 12);
        n->pos.vy = t->pos.vy + t->frame * 30 + rand() % 600 - 800;
        n->pos.vz = t->pos.vz + (rcos(a) * 400 >> 12);
        n->kind = t->kind;
    }
    if (++t->frame == 30)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/mod/nonmatchings/mod", mod_motes_task);
#endif

void mod_target_task(void)
{
    ModTarget *t = (ModTarget *)&D_80162978[D_8015169C];
    ModSprite *n;
    SVECTOR d, *p;
    short i, a, dist;

    if (D_80062D98)
        return;
    if (t->frame == 10) {
        a = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n = (ModSprite *)&D_80162978[battle_task_start(mod_serpent_task)];
        n->pos.vx = t->from.vx - (rsin(a) * 4800 >> 12);
        n->pos.vz = t->from.vz - (rcos(a) * 4800 >> 12);
        n->pos.vy = -1200;
        for (i = 0; i < 16; i++) {
            p = &mod_trail[i];
            p->vx = n->pos.vx;
            p->vy = n->pos.vy;
            p->vz = n->pos.vz;
        }
        d.vx = t->to.vx - n->pos.vx;
        d.vz = t->to.vz - n->pos.vz;
        dist = SquareRoot0(d.vx * d.vx + d.vz * d.vz);
        n->size = 0;
        n->time = dist / 200;
        n->vel.vx = rsin(a) * 200 >> 12;
        n->vel.vz = rcos(a) * 200 >> 12;
        n->vel.vy = 1000 / dist;
        t->end = n->time + 10;
    }
    if (t->frame == 34) {
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(&t->from);
        snd_request.arg[1] = 0x69;
        snd_submit_request();
    }
    if (t->frame == t->end) {
        n = (ModSprite *)&D_80162978[battle_task_start(mod_landing_task)];
        n->pos.vx = t->to.vx;
        n->pos.vy = t->to.vy;
        n->pos.vz = t->to.vz;
        n->size = 0;
        for (i = 0; i < 32; i++) {
            n = (ModSprite *)&D_80162978[battle_task_start(mod_circle_task)];
            n->pos.vx = t->to.vx;
            n->pos.vy = t->to.vy;
            n->pos.vz = t->to.vz;
            n->kind = rand() % 2;
            n->time = rand() % 4;
            n->size = 0;
            n->angle = i * 128;
        }
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0x10;
        battle_ease_start(0x1000, 10);
        snd_request.id = 0x29;
        snd_request.arg[0] = battle_pan_of(&t->to);
        snd_request.arg[1] = 0x241;
        snd_submit_request();
    }
    if (t->frame == t->end + 20)
        battle_queue_target_hit(t->target);
    if (t->frame == t->end + 40) {
        n = (ModSprite *)&D_80162978[battle_task_start(mod_motes_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &n->pos);
        n->kind = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(&t->from);
        snd_request.arg[1] = 0x1F;
        snd_submit_request();
    }
    if (t->frame == t->end + 60) {
        n = (ModSprite *)&D_80162978[battle_task_start(mod_motes_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &n->pos);
        n->kind = 1;
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(&t->from);
        snd_request.arg[1] = 8;
        snd_submit_request();
    }
    if (++t->frame == t->end + 90) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

#ifdef NON_MATCHING
/* Addressing: the game puts the base of the actors' places (D_801518E4[0].node.pos) in a register before the index;
 * this C gets the base after it, or folds node into the base and pos into the loads (pointer, field and cast forms
 * tried). */
void mod_target(int target, int attacker)
{
    ModTarget *t = (ModTarget *)&D_80162978[battle_task_start(mod_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->from);
    t->to.vx = D_801518E4[target].node.pos.vx;
    t->to.vy = D_801518E4[target].node.pos.vy;
    t->to.vz = D_801518E4[target].node.pos.vz;
    t->attacker = attacker;
    t->target = target;
    t->end = 300;
}
#else
INCLUDE_ASM("asm/magic/mod/nonmatchings/mod", mod_target);
#endif

void mod_begin(int targets, int attacker)
{
    battle_task_start(mod_flip_task);
    battle_queue_tim(mod_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, mod_target);
}
