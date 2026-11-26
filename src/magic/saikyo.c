/* MAGIC/SAIKYO.BIN: 0x801B0000-0x801B118C, then its texture, models, sprites and draw records, and the packet buffers.
 * A burst high over the field (at 0, -1200, 0): for 30 frames a glowing ball swells there under a cycling halo while
 * it sheds rings (battle tasks, 4 a frame to frame 12) and the camera's aim shakes; for 20 frames two growing domes
 * spread under it, shedding sparks, rubble and puffs flung out along the ground; the scene fogs to black, a screen flash
 * at 12-32, effect 0x164 at the start, every target hit at frame 40. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* The timeline, the ball and the domes: where they are. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR mid; /* the targets' middle */
} SaikyoTask;

/* A ring, a piece of rubble, a spark or a puff. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short spin;
    short kind; /* its sprites, model or frame */
} SaikyoBit;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int rsin(int a);
int rcos(int a);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
int battle_task60_start(void (*fn)(void));

extern short D_801590D4; /* the battle task running */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */
extern BattleVec D_801031E8; /* the point the camera looks at */

extern unsigned char saikyo_tim[]; /* the texture (a TIM) */
extern unsigned char saikyo_dome_model0[], saikyo_dome_model1[]; /* the domes */
extern unsigned char saikyo_ball_model[]; /* the ball */
extern int saikyo_puff_frames; /* the puffs' frames */
extern BattleSpriteSet saikyo_ring_set; /* the rings */
extern unsigned char *saikyo_ring_sprites[7]; /* their sprites */
extern short saikyo_flash_level; /* the flash's level */
extern BattleDraw saikyo_ball_draw; /* the ball and its halo */
extern void *saikyo_halo_models[8]; /* the halo's models, a frame each */
extern BattleSpriteSet saikyo_glow_set; /* the glow */
extern short saikyo_ball_level; /* the ball's level: 16, down a frame from frame 15 */
extern BattleSpriteSet saikyo_puff_set; /* a puff */
extern BattleDraw saikyo_rubble_draw; /* rubble */
extern void *saikyo_rubble_models[4]; /* its models */
extern BattleSpriteSet saikyo_spark_set; /* a spark */
extern BattleDraw saikyo_dome_draw; /* the domes */
extern SVECTOR saikyo_dome_rot; /* the domes' turn */
extern VECTOR saikyo_ball_scale, saikyo_rubble_scale, saikyo_dome_scale; /* scales */
extern unsigned char saikyo_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *saikyo_packet; /* the next free packet */
extern short saikyo_targets; /* the targets */

void saikyo_begin(int targets, int attacker);

void saikyo_start(int targets, int attacker)
{
    saikyo_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void saikyo_flip_task(void)
{
    SaikyoTask *t = (SaikyoTask *)&D_80162978[D_8015169C];

    saikyo_packet = saikyo_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A ring flung off the ball (a battle task): turning, 12 frames, dimming from frame 4. */
void saikyo_ring_task(void)
{
    SaikyoBit *p = (SaikyoBit *)&D_801621F0[D_801590D4];
    MATRIX m, rm;
    SVECTOR r;
    long flag;
    short i;
    short f;
    unsigned char c;

    r.vy = 0;
    r.vx = 0;
    r.vz = p->frame << 8;
    for (i = 0; i < 3; i++)
        m.m[i][0] = m.m[i][1] = m.m[i][2] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&p->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1400;
    RotMatrixYXZ(&r, &rm);
    MulMatrix(&m, &rm);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    f = p->frame;
    if (f >= 4)
        c = 12 - f;
    else
        c = 8;
    saikyo_ring_set.data = saikyo_ring_sprites[p->kind];
    saikyo_ring_set.r = saikyo_ring_set.g = saikyo_ring_set.b = c << 4;
    D_80163C74 = battle_draw_sprite_set(&saikyo_ring_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == 12)
        p->state = -1;
}

/* The screen flash: up over 16 frames, down from 17, 32 frames. */
void saikyo_flash_task(void)
{
    SaikyoTask *t = (SaikyoTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(saikyo_flash_level, saikyo_flash_level >> 2, 0);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        saikyo_flash_level += 15;
    if (t->frame > 16)
        saikyo_flash_level -= 15;
    if (++t->frame == 32)
        t->state = -1;
}

/* The ball: swells under its cycling halo and glow, shedding rings to frame 12 and shaking the camera's aim; dims
 * from frame 15, 30 frames. */
void saikyo_ball_task(void)
{
    SaikyoTask *t = (SaikyoTask *)&D_80162978[D_8015169C];
    SaikyoBit *c;
    MATRIX m, cm;
    SVECTOR r, v;
    long flag;
    short i;
    int level;

    r.vz = 0;
    r.vx = 0;
    r.vy = 0;
    RotMatrix(&r, &m);
    saikyo_ball_scale.vx = saikyo_ball_scale.vy = saikyo_ball_scale.vz = t->frame << 10;
    ScaleMatrix(&m, &saikyo_ball_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    saikyo_ball_draw.model = saikyo_ball_model;
    saikyo_ball_draw.flags = 0xA8;
    saikyo_ball_draw.shade = 0x1000 - saikyo_ball_level * 128;
    saikyo_packet = battle_draw_part(&saikyo_ball_draw, D_801517C0->ot, 12, saikyo_packet);
    saikyo_ball_draw.model = saikyo_halo_models[t->frame % 8];
    saikyo_ball_draw.flags = 0x28;
    level = saikyo_ball_level << 3;
    saikyo_ball_draw.shade = level;
    saikyo_packet = battle_draw_part(&saikyo_ball_draw, D_801517C0->ot, 12, saikyo_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    level = saikyo_ball_level << 3;
    saikyo_glow_set.r = saikyo_glow_set.g = saikyo_glow_set.b = level;
    saikyo_packet = battle_draw_sprite_set(&saikyo_glow_set, D_801517C0->ot, 12, saikyo_packet);
    if (D_80062D98)
        return;
    if (t->frame < 12) {
        for (i = 0; i < 4; i++) {
            c = (SaikyoBit *)&D_801621F0[battle_task60_start(saikyo_ring_task)];
            c->pos.vx = t->pos.vx;
            c->pos.vy = t->pos.vy;
            c->pos.vz = t->pos.vz;
            v.vy = 400;
            v.vz = 0;
            v.vx = 0;
            r.vx = rand() % 4096;
            r.vz = rand() % 4096;
            r.vy = 0;
            RotMatrixYXZ(&r, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &c->vel, &flag);
            c->kind = rand() % 7;
        }
    }
    D_801031E8.y += 0x20 - (short)(t->frame % 2) * 64;
    if (t->frame >= 15)
        saikyo_ball_level--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A puff: its sprites play once where it was flung. */
void saikyo_puff_task(void)
{
    SaikyoBit *t = (SaikyoBit *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    saikyo_puff_set.frame = t->frame;
    saikyo_packet = battle_draw_sprite_set(&saikyo_puff_set, D_801517C0->ot, 12, saikyo_packet);
    if (D_80062D98)
        return;
    if (++t->frame == saikyo_puff_frames)
        t->state = -1;
}

/* A piece of rubble: spins as it rises, fading, 15 frames. */
void saikyo_rubble_task(void)
{
    SaikyoBit *t = (SaikyoBit *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    SVECTOR r;
    int shade;

    r.vy = 0;
    r.vx = 0;
    r.vz = t->spin;
    RotMatrix(&r, &m);
    saikyo_rubble_scale.vx = saikyo_rubble_scale.vy = saikyo_rubble_scale.vz = 0x1000;
    ScaleMatrix(&m, &saikyo_rubble_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    shade = 0x80 - (t->frame << 3);
    saikyo_rubble_draw.shade = shade;
    saikyo_rubble_draw.model = saikyo_rubble_models[t->kind];
    saikyo_packet = battle_draw_part(&saikyo_rubble_draw, D_801517C0->ot, 12, saikyo_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 400;
    t->spin += 0x100;
    if (++t->frame == 15)
        t->state = -1;
}

/* A spark (kind its frame): rises, fading, 15 frames. */
void saikyo_spark_task(void)
{
    SaikyoBit *t = (SaikyoBit *)&D_80162978[D_8015169C];
    unsigned char grey;

    battle_place_scaled(&t->pos, 0x2000, 0);
    saikyo_spark_set.frame = t->kind;
    grey = 0x80 - t->frame * 8;
    saikyo_spark_set.r = saikyo_spark_set.g = saikyo_spark_set.b = grey;
    saikyo_packet = battle_draw_sprite_set(&saikyo_spark_set, D_801517C0->ot, 12, saikyo_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 300;
    if (++t->frame == 15)
        t->state = -1;
}

/* The domes: two turning, growing and fading, the lower on the ground; each frame a spark (placed twice: the game
 * moves the one it started), rubble every other frame and three puffs, flung out as far as the domes reach. 20
 * frames. */
void saikyo_domes_task(void)
{
    SaikyoTask *t = (SaikyoTask *)&D_80162978[D_8015169C];
    SaikyoBit *c;
    MATRIX cm, m;
    short i, a, r;

    saikyo_dome_rot.vx = 0;
    saikyo_dome_rot.vy = t->frame << 6;
    saikyo_dome_rot.vz = 0;
    RotMatrixYXZ(&saikyo_dome_rot, &m);
    saikyo_dome_scale.vx = saikyo_dome_scale.vy = saikyo_dome_scale.vz = t->frame * 2000;
    ScaleMatrix(&m, &saikyo_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    saikyo_dome_draw.shade = 0x80 - t->frame * 6;
    saikyo_dome_draw.model = saikyo_dome_model0;
    saikyo_packet = battle_draw_part(&saikyo_dome_draw, D_801517C0->ot, 12, saikyo_packet);
    RotMatrix(&saikyo_dome_rot, &m);
    saikyo_dome_scale.vx = saikyo_dome_scale.vy = saikyo_dome_scale.vz = t->frame * 800;
    ScaleMatrix(&m, &saikyo_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    saikyo_dome_draw.shade = 0x80 - t->frame * 6;
    saikyo_dome_draw.model = saikyo_dome_model1;
    saikyo_packet = battle_draw_part(&saikyo_dome_draw, D_801517C0->ot, 12, saikyo_packet);
    if (D_80062D98)
        return;
    r = t->frame * 240;
    c = (SaikyoBit *)&D_80162978[battle_task_start(saikyo_spark_task)];
    for (i = 0; i < 2; i++) {
        a = rand() % 4096;
        c->pos.vx = rcos(a) * r >> 12;
        c->pos.vz = rsin(a) * r >> 12;
        c->pos.vy = 0;
        c->kind = rand() % 16;
    }
    if (!(t->frame & 1)) {
        c = (SaikyoBit *)&D_80162978[battle_task_start(saikyo_rubble_task)];
        a = rand() % 4096;
        c->pos.vx = rcos(a) * r >> 12;
        c->pos.vz = rsin(a) * r >> 12;
        c->pos.vy = 0;
        c->kind = rand() % 4;
        c->spin = rand() % 4096;
    }
    for (i = 0; i < 3; i++) {
        c = (SaikyoBit *)&D_80162978[battle_task_start(saikyo_puff_task)];
        a = rand() % 4096;
        c->pos.vx = rcos(a) * r >> 12;
        c->pos.vz = rsin(a) * r >> 12;
        c->pos.vy = 0;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* The timeline: the ball and domes and effect 0x164 at 0, the flash at 12, the fog back at 28, the hits at 40. */
void saikyo_timeline_task(void)
{
    SaikyoTask *t = (SaikyoTask *)&D_80162978[D_8015169C];
    SaikyoTask *c;
    MATRIX unused1;
    VECTOR unused2;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (SaikyoTask *)&D_80162978[battle_task_start(saikyo_ball_task)];
        c->pos.vx = 0;
        c->pos.vy = -1200;
        c->pos.vz = 0;
        c = (SaikyoTask *)&D_80162978[battle_task_start(saikyo_domes_task)];
        c->pos.vx = 0;
        c->pos.vy = -1200;
        c->pos.vz = 0;
        battle_play_effect_at_actor(0x164, -1, 0x40);
    }
    if (t->frame == 12)
        battle_task_start(saikyo_flash_task);
    if (t->frame == 28)
        battle_ease_start(0, 16);
    if (t->frame == 40) {
        for (i = 0; i < 10; i++) {
            if (saikyo_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 50)
        t->state = -1;
}

void saikyo_begin(int targets, int attacker)
{
    SaikyoTask *t;

    battle_task_start(saikyo_flip_task);
    battle_queue_tim(saikyo_tim, 0, 0, 0);
    saikyo_targets = targets;
    t = (SaikyoTask *)&D_80162978[battle_task_start(saikyo_timeline_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->mid);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 16);
}
