/* MAGIC/FUBUKI.BIN, a blizzard: an identity matrix of read-only data, 0x801B0020-0x801B0FB0, then its textures,
 * models and sprites and the two packet buffers. From each target's task (4 frames apart): a funnel of wind turns from
 * the attacker's bone 8 toward the target, 400 snow dots drift over the screen, at frame 8 a flake fills the screen
 * (sound 0xB0, the scene dimmed), from 15 a gust every 5 frames rushes at the target, the hit and sound 0x95 at 45 and
 * bursts of snow on it from 42 to 48. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the grey as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char rgbc[4];
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A target's task: from the attacker's bone 8 to the target's bone 0, 65 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} FubukiShot;

/* The funnel (stretched to length), the screen flake, a gust (moving by dx, 40, dz a frame), a burst of snow. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12[3];
    short length;
} FubukiTask;

/* A snow dot on the screen. */
typedef struct {
    short pad0;
    short x, y;
    short pad6;
} FubukiDot;

const MATRIX fubuki_identity = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};

int rsin(int a);
int rcos(int a);
int rand(void);
int ratan2(int y, int x);
int SquareRoot0(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
int battle_task60_start(void (*fn)(void));

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */
extern unsigned char D_800F8380; /* 7: the scene fades */

extern unsigned char fubuki_tim[]; /* the texture (a TIM) */
extern int fubuki_burst_frames; /* a burst's frame count, in its sprite file */
extern BattleSpriteSet fubuki_burst; /* a burst of snow */
extern BattleSpriteSet fubuki_flake; /* the screen flake */
extern short fubuki_flake_grey; /* the flake's brightness, /16 */
extern short fubuki_dots_grey; /* the snow dots' */
extern VECTOR fubuki_funnel_scale; /* the funnel's scale */
extern BattleDraw fubuki_funnel_draw; /* the funnel */
extern SVECTOR fubuki_funnel_turn; /* its turn */
extern BattleDraw fubuki_gust_draw; /* a gust */
extern short fubuki_angle; /* the angle from the attacker to the target */
extern FubukiDot fubuki_dots[400];
extern unsigned char fubuki_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *fubuki_packet; /* the next free packet */
extern MATRIX fubuki_aim; /* turned from the attacker to the target */

void fubuki_begin(int targets, int attacker);
void fubuki_draw_dots(short grey);

void fubuki_start(int targets, int attacker)
{
    fubuki_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void fubuki_flip_task(void)
{
    FubukiTask *t = (FubukiTask *)&D_80162978[D_8015169C];

    fubuki_packet = (unsigned int *)fubuki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A burst of snow on the target (a battle task, not an effect one). */
void fubuki_burst_task(void)
{
    FubukiTask *t = (FubukiTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x1000, 0);
    fubuki_burst.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&fubuki_burst, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= fubuki_burst_frames)
        t->state = -1;
}

/* The screen flake: drifting, fading in over 8 frames and out from 38 to 45, in front of everything. */
void fubuki_flake_task(void)
{
    VECTOR scale;
    MATRIX m = fubuki_identity;
    FubukiTask *t;

    scale.vx = scale.vy = scale.vz = 0xC00;
    t = (FubukiTask *)&D_80162978[D_8015169C];
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    fubuki_flake.rgbc[0] = fubuki_flake.rgbc[1] = fubuki_flake.rgbc[2] = fubuki_flake_grey * 16;
    D_80163C74 = battle_draw_sprite_set(&fubuki_flake, D_801517C0->tail, 1, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += 4;
    t->pos.vy += 4;
    if (t->frame < 8)
        fubuki_flake_grey++;
    if (t->frame >= 38)
        fubuki_flake_grey--;
    if (++t->frame == 45)
        t->state = -1;
}

/* Order: the game sets i before working out the loop's constants and keeps them in other registers (z is the order
 * table's depth, a variable so it stays out of the address as the game's does). */
#ifdef NON_MATCHING
/* Draws the snow dots, grey << 4. */
void fubuki_draw_dots(grey)
short grey;
{
    TILE_1 *p;
    short i;
    int c, z;

    c = grey << 4;
    z = 16;
    for (i = 0; i < 400; i++) {
        p = D_80163C74;
        p->code = 0x6A;
        p->tag = 0x02000000;
        p->x0 = fubuki_dots[i].x;
        p->y0 = fubuki_dots[i].y;
        p->r0 = c;
        p->g0 = c;
        p->b0 = c;
        p->tag = (p->tag & 0xFF000000) | (D_801517C0->ot[z] & 0xFFFFFF);
        D_80163C74 = p + 1;
        D_801517C0->ot[z] = (D_801517C0->ot[z] & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
    }
}
#else
INCLUDE_ASM("asm/magic/fubuki/nonmatchings/fubuki", fubuki_draw_dots);
#endif

/* The snow dots for 50 frames, drifting down and right, fading in over 8 and out from 43. */
void fubuki_dots_task(void)
{
    FubukiTask *t = (FubukiTask *)&D_80162978[D_8015169C];
    short i, step;

    fubuki_draw_dots(fubuki_dots_grey);
    if (D_80062D98)
        return;
    for (i = 0; i < 400; i++) {
        step = i % 2 * 2 + 2;
        fubuki_dots[i].x = (fubuki_dots[i].x + step) % 320;
        fubuki_dots[i].y = (fubuki_dots[i].y + step) % 160;
    }
    if (t->frame < 8)
        fubuki_dots_grey++;
    if (t->frame >= 43)
        fubuki_dots_grey--;
    if (++t->frame == 50)
        t->state = -1;
}

/* The funnel: turning, narrowing for 30 frames. */
void fubuki_funnel_task(void)
{
    FubukiTask *t = (FubukiTask *)&D_80162978[D_8015169C];
    MATRIX m, w;

    fubuki_funnel_turn.vy = t->frame * 128;
    RotMatrix(&fubuki_funnel_turn, &m);
    MulMatrix0(&fubuki_aim, &m, &m);
    fubuki_funnel_scale.vy = t->length;
    fubuki_funnel_scale.vx = fubuki_funnel_scale.vz = 0x5DC0 - t->frame * 800;
    ScaleMatrix(&m, &fubuki_funnel_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    fubuki_funnel_draw.shade = t->frame * 6;
    D_80163C74 = battle_draw_part(&fubuki_funnel_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* A gust: growing for 20 frames, brightest from 12. */
void fubuki_gust_task(void)
{
    MATRIX w;
    VECTOR scale;
    MATRIX m = fubuki_identity;
    FubukiTask *t = (FubukiTask *)&D_80162978[D_8015169C];
    short fade;

    fade = t->frame < 12 ? 8 : 20 - t->frame;
    scale.vx = scale.vy = scale.vz = t->frame * 480;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    fubuki_gust_draw.shade = 0x1000 - fade * 512;
    D_80163C74 = battle_draw_part(&fubuki_gust_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vy += 40;
    t->pos.vx += t->dx;
    t->pos.vz += t->dz;
    if (++t->frame == 20)
        t->state = -1;
}

void fubuki_target_task(void)
{
    FubukiShot *t = (FubukiShot *)&D_80162978[D_8015169C];
    FubukiTask *n;
    SVECTOR dir;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_task_start(fubuki_dots_task);
        fubuki_angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n = (FubukiTask *)&D_80162978[battle_task_start(fubuki_funnel_task)];
        n->pos.vx = t->from.vx;
        n->pos.vy = t->from.vy;
        n->pos.vz = t->from.vz;
        dir.vx = t->to.vx - t->from.vx;
        dir.vy = t->to.vy - t->from.vy;
        dir.vz = t->to.vz - t->from.vz;
        battle_look_matrix(&dir, &fubuki_aim);
        n->length = (short)SquareRoot0(dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz) * 0x1500 / 2800;
    }
    if (t->frame == 8) {
        n = (FubukiTask *)&D_80162978[battle_task_start(fubuki_flake_task)];
        n->pos.vy = n->pos.vx = -100;
        n->pos.vz = 2000;
        battle_play_effect_at_actor(0xB0, -1, 0x40);
        D_800F8380 |= 7;
    }
    if (t->frame >= 15 && t->frame < 30 && !(t->frame % 5)) {
        n = (FubukiTask *)&D_80162978[battle_task_start(fubuki_gust_task)];
        n->dx = (unsigned)(rsin(fubuki_angle + 0x800) * 15) >> 10;
        n->dz = (unsigned)(rcos(fubuki_angle + 0x800) * 15) >> 10;
        n->pos.vx = t->to.vx - n->dx * 10;
        n->pos.vy = t->to.vy + 400;
        n->pos.vz = t->to.vz - n->dz * 10;
    }
    if (t->frame == 45) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x95, t->target, 0x40);
    }
    if (t->frame >= 42 && t->frame < 49) {
        for (i = 0; i < 2; i++) {
            n = (FubukiTask *)&D_801621F0[battle_task60_start(fubuki_burst_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
            n->pos.vx += rand() % 1000 - 500;
            n->pos.vy += rand() % 1000 - 500;
            n->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++t->frame == 65) {
        D_800F8380 &= 0xF8;
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void fubuki_target(int target, int attacker)
{
    FubukiShot *t = (FubukiShot *)&D_80162978[battle_task_start(fubuki_target_task)];
    short i;

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    for (i = 0; i < 400; i++) {
        fubuki_dots[i].x = rand() % 320;
        fubuki_dots[i].y = rand() % 160;
    }
}

void fubuki_begin(int targets, int attacker)
{
    battle_task_start(fubuki_flip_task);
    battle_queue_tim(fubuki_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, fubuki_target);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 5);
}
