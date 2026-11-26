/* MAGIC/PINK.BIN: 0x801B0000-0x801B12EC, then its texture, models and sprites, and past the file its packet buffers
 * and pools. AWA.BIN's spray and wave run from the attacker's bone 8 to the targets' middle while the screen flashes
 * purple; at frame 48 a spinning model swells on each target, throwing up a fountain of sprite streaks (a pool of 150
 * of the file's own, as KONA.BIN's) for 20 frames; drops burst meanwhile; the hit at 80. Sound 0x11F at the attacker,
 * 0x19B with the fountains. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The run: from the attacker's bone 8 to the targets' middle, 110 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos, mid;
} PinkMain;

/* The spray: bubbles born at pos, which moves by vel a frame, fanned out along angle. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle, pad16, pad18;
    short spread;
} PinkSpray;

/* The wave rolling along the spray. */
typedef struct {
    short state, frame;
    SVECTOR pos, rot;
    short pad14[2];
    short length, spread;
} PinkWave;

/* A drop bursting, and the fountain on a target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} PinkDrop;

typedef union {
    PinkMain main;
    PinkSpray spray;
    PinkWave wave;
    PinkDrop drop;
} PinkTask;
#define TASK(i) ((PinkTask *)&D_80162978[i])

/* A streak of the pool: thrown up by vel, falling, its sprite by kind. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short pad14;
    short kind;
    short pad18[4];
} PinkStreak;

/* A bubble of the spray's pool. */
typedef struct {
    short used, dist, angle, age;
} PinkBubble;

void *battle_flash_view(int r, int g, int b);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
int rand(void);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);

extern unsigned char pink_texture[]; /* the texture */
extern int pink_drop_frames; /* the drop's frame count, in its sprite file */
extern short pink_done; /* set when the run ends: the streaks end */
extern BattleSpriteSet pink_drop; /* the drop */
extern BattleSpriteSet pink_bubble; /* a bubble, its grey set */
extern short pink_wave_shade; /* the wave's shade, /16 */
extern VECTOR pink_wave_scale; /* its scale */
extern BattleDraw pink_wave_draw; /* the wave */
extern BattleSpriteSet pink_streak_set; /* a streak */
extern unsigned char *pink_streak_sprites[2]; /* its sprites by kind */
extern BattleDraw pink_fountain_draw; /* the fountain's model */
extern SVECTOR pink_fountain_rot; /* its turn */
extern short pink_flash_level; /* the flash's level */
extern unsigned char pink_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *pink_packet; /* the next free packet */
extern short pink_targets; /* the targets */
extern PinkBubble pink_bubbles[200];
extern PinkStreak pink_streaks[150];
extern short pink_streak; /* the streak running */

void pink_begin(int targets, int attacker);

void pink_start(int targets, int attacker)
{
    pink_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void pink_flip_task(void)
{
    PinkDrop *t = (PinkDrop *)TASK(D_8015169C);

    pink_packet = pink_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void pink_drop_task(void)
{
    PinkDrop *t = (PinkDrop *)TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x1000, 0);
    pink_drop.frame = t->frame;
    pink_packet = battle_draw_sprite_set(&pink_drop, D_801517C0->ot, 12, pink_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= pink_drop_frames)
        t->state = -1;
}

/* A free bubble of the pool, marked used, its age 0; 0 if none. */
PinkBubble *pink_new_bubble(void)
{
    short i;

    for (i = 0; i < 200; i++) {
        if (!pink_bubbles[i].used) {
            pink_bubbles[i].used = 1;
            pink_bubbles[i].age = 0;
            return &pink_bubbles[i];
        }
    }
    return 0;
}

void pink_draw_bubbles(PinkSpray *t);

/* AWA.BIN's bubbles; as there, two registers: the game loads the CLUT pointer after 0x66666667 and copies the age
 * before comparing it. */
#ifdef NON_MATCHING
void pink_draw_bubbles(PinkSpray *t)
{
    SVECTOR rot, v;
    MATRIX m;
    long flag[3];
    short i;
    int shade;

    rot.vx = rot.vz = 0;
    rot.vy = t->angle;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = m.t[1] = m.t[2] = 0;
    for (i = 0; i < 200; i++) {
        if (!pink_bubbles[i].used)
            continue;
        v.vx = rcos(pink_bubbles[i].angle) * pink_bubbles[i].dist * pink_bubbles[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vy = rsin(pink_bubbles[i].angle) * pink_bubbles[i].dist * pink_bubbles[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vz = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, flag);
        v.vx += t->pos.vx + t->vel.vx * pink_bubbles[i].age;
        v.vy += t->pos.vy + t->vel.vy * pink_bubbles[i].age;
        v.vz += t->pos.vz + t->vel.vz * pink_bubbles[i].age;
        if (pink_bubbles[i].age > 16)
            shade = 25 - pink_bubbles[i].age;
        else
            shade = 8;
        battle_place_scaled(&v, (short)(pink_bubbles[i].age * 64 + 0x800), 0);
        pink_bubble.r = pink_bubble.g = pink_bubble.b = shade * 16;
        pink_packet = battle_draw_sprite_set(&pink_bubble, D_801517C0->ot, 12, pink_packet);
    }
}
#else
INCLUDE_ASM("asm/magic/pink/nonmatchings/pink", pink_draw_bubbles);
#endif

void pink_spray_task(void)
{
    PinkSpray *t = (PinkSpray *)TASK(D_8015169C);
    PinkBubble *b;
    short i, n;

    pink_draw_bubbles(t);
    if (D_80062D98)
        return;
    t->spread += 10;
    if (t->frame >= 1 && t->frame <= 24) {
        for (i = 0; i < 4; i++) {
            b = pink_new_bubble();
            if (!b)
                continue;
            b->dist = rand() % 800;
            b->angle = rand() & 0xFFF;
        }
    }
    for (i = 0, n = 0; i < 200; i++) {
        if (!pink_bubbles[i].used)
            continue;
        pink_bubbles[i].angle -= 0x80;
        if (++pink_bubbles[i].age == 25)
            pink_bubbles[i].used = 0;
        n++;
    }
    if (++t->frame >= 26 && !n)
        t->state = -1;
}

void pink_wave_task(void)
{
    PinkWave *t = (PinkWave *)TASK(D_8015169C);
    MATRIX m, cm;

    t->rot.vx = -t->frame << 7;
    RotMatrixYXZ(&t->rot, &m);
    pink_wave_scale.vy = t->length;
    pink_wave_scale.vx = pink_wave_scale.vz = (t->spread + 0x100) * 26;
    ScaleMatrix(&m, &pink_wave_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    pink_wave_draw.shade = pink_wave_shade << 4;
    pink_packet = battle_draw_part(&pink_wave_draw, D_801517C0->ot, 12, pink_packet);
    if (D_80062D98)
        return;
    t->spread += 10;
    if (t->frame < 8)
        pink_wave_shade++;
    if (t->frame >= 38)
        pink_wave_shade--;
    if (++t->frame == 45)
        t->state = -1;
}

/* A streak of the pool (pink_streak the one running): grows with its kind, fades over its last 8 frames, falls. */
void pink_streak_task(void)
{
    PinkStreak *t = &pink_streaks[pink_streak];
    BattleSpriteSet *set;
    unsigned char *r, *g, *b;
    unsigned char grey;

    battle_place_scaled(&t->pos, (short)(t->kind * 0x800 + 0x800), 0);
    set = &pink_streak_set;
    r = &set->r;
    g = &set->g;
    b = &set->b;
    set->data = pink_streak_sprites[t->kind];
    if (t->frame >= 22)
        grey = (30 - t->frame) << 4;
    else
        grey = 0x80;
    *r = *g = *b = grey;
    pink_packet = battle_draw_sprite_set(&pink_streak_set, D_801517C0->ot, 12, pink_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 10;
    if (++t->frame == 30)
        t->state = -1;
}

short pink_new_streak(void);

/* The fountain on a target: its model spinning and swelling from the target's hit bone, throwing up a streak each
 * frame for 20; 40 frames. */
void pink_fountain_task(void)
{
    PinkDrop *t = (PinkDrop *)TASK(D_8015169C);
    PinkStreak *s;
    MATRIX m, rm;
    long flag;
    short i, a;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 240 + 0x800;
    RotMatrixYXZ(&pink_fountain_rot, &rm);
    MulMatrix(&m, &rm);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    pink_fountain_draw.shade = t->frame * 100;
    pink_packet = battle_draw_part(&pink_fountain_draw, D_801517C0->ot, 12, pink_packet);
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        s = &pink_streaks[pink_new_streak()];
        s->pos.vx = t->pos.vx;
        s->pos.vy = -rand() % 100;
        s->pos.vz = t->pos.vz;
        a = rand() % 4096;
        s->vel.vx = (unsigned int)(rsin(a) * 15) >> 10; /* the short keeps the same bits as >> */
        s->vel.vz = (unsigned int)(rcos(a) * 15) >> 10;
        s->vel.vy = -150 - rand() % 50;
        s->kind = rand() % 2;
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* The run: the flash up to frame 16 and down from 95; the spray and wave at once, the fountains at 48, the hit at 80. */
void pink_main_task(void)
{
    PinkMain *t = (PinkMain *)TASK(D_8015169C);
    PinkTask *n;
    SVECTOR v;
    short angle, i;

    D_80163C74 = battle_flash_view(pink_flash_level, 0, pink_flash_level);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        pink_flash_level += 4;
    if (t->frame >= 95)
        pink_flash_level -= 4;
    if (!t->frame) {
        angle = ratan2(t->mid.vx - t->pos.vx, t->mid.vz - t->pos.vz);
        n = TASK(battle_task_start(pink_spray_task));
        n->spray.pos.vx = t->pos.vx;
        n->spray.pos.vy = t->pos.vy;
        n->spray.pos.vz = t->pos.vz;
        n->spray.vel.vx = (t->mid.vx - t->pos.vx) / 20;
        n->spray.vel.vy = 0;
        n->spray.vel.vz = (t->mid.vz - t->pos.vz) / 20;
        n->spray.spread = 0;
        n->spray.angle = angle;
        n = TASK(battle_task_start(pink_wave_task));
        n->wave.pos.vx = t->pos.vx;
        n->wave.pos.vy = t->pos.vy;
        n->wave.pos.vz = t->pos.vz;
        n->wave.rot.vz = 0x400;
        n->wave.rot.vy = angle - 0x400;
        v.vx = t->mid.vx - t->pos.vx;
        v.vz = t->mid.vz - t->pos.vz;
        n->wave.length = (short)SquareRoot0(v.vx * v.vx + v.vz * v.vz) * 5376 / 2800;
        n->wave.spread = 0;
    }
    if (t->frame == 48) {
        for (i = 0; i < 10; i++) {
            if (pink_targets >> i & 1) {
                n = TASK(battle_task_start(pink_fountain_task));
                battle_bone_position(i, D_801518E4[i].bone[0], &n->drop.pos);
            }
        }
        battle_play_effect_at_actor(0x19B, -1, 0x40);
    }
    if (t->frame == 80) {
        for (i = 0; i < 10; i++) {
            if (pink_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 110) {
        pink_done = 1;
        t->state = -1;
    }
}

/* Runs the streaks; ends with the run. */
void pink_streaks_task(void)
{
    PinkMain *t = (PinkMain *)TASK(D_8015169C);
    PinkStreak *p = pink_streaks;

    for (pink_streak = 0; pink_streak < 150; pink_streak++, p++) {
        if (p->state == 1) {
            pink_streak_task();
            if (p->state == -1)
                p->state = p->frame = 0;
        }
    }
    if (pink_done == 1)
        t->state = -1;
}

void pink_streaks_start(void)
{
    PinkStreak *p = pink_streaks;
    short i;

    for (i = 0; i < 150; i++) {
        p->state = p->frame = 0;
        p++;
    }
    battle_task_start(pink_streaks_task);
}

/* A free streak, now taken. With all 150 taken it plays sound 6 and returns what that left. */
short pink_new_streak(void)
{
    PinkStreak *p = pink_streaks;
    short i;

    for (i = 0; i < 150; i++, p++) {
        if (!p->state) {
            p->state = 1;
            return i;
        }
    }
    battle_play_effect_at_actor(6, -1, 0x40);
    FALL_OFF;
}

void pink_begin(int targets, int attacker)
{
    PinkMain *t;
    short i;

    battle_task_start(pink_flip_task);
    battle_queue_tim(pink_texture, 0, 0, 0);
    pink_targets = targets;
    t = (PinkMain *)TASK(battle_task_start(pink_main_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_targets_middle(targets, &t->mid);
    for (i = 0; i < 200; i++)
        pink_bubbles[i].used = 0;
    pink_streaks_start();
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x11F, attacker, 0x40);
}
