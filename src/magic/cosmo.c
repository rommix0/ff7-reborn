/* MAGIC/COSMO.BIN: 0x801B0000-0x801B1D08, then its texture, models and sprite sets. Cosmo Memory: over the attacker
 * rings of rock spin up and a ball of fire grows, throwing sparks; it falls on the targets' middle, flashes the view
 * and bursts in a column of fire and rocks, shaking the camera, before the targets are hit (frame 230). Sounds 0x128,
 * 0x1AA at the start, 0x182 and 0x20D, 0x25A at the fall. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
int battle_task60_start(void (*fn)(void));
int battle_pan_of(SVECTOR *v);

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */
extern BattleVec D_801031E8; /* the camera's target */
extern unsigned char D_800FAFDC; /* set while the effect holds the battle's camera */

/* What Cosmo's tasks share: where, how it moves, its turn and which model. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short angle;
    short kind;
    short pad18[3];
    short attacker;
} CosmoTask;

extern unsigned char cosmo_texture[]; /* the texture */
extern unsigned char cosmo_ball_model[], cosmo_ball_model2[]; /* the fire ball's two models */
extern unsigned char cosmo_column_model[]; /* the column's core */
extern unsigned char cosmo_burst_model[]; /* the burst's core */
extern int cosmo_spark_frames; /* the sparks' frames */
extern unsigned char cosmo_camera[]; /* the camera's script */
extern short cosmo_flash_r, cosmo_flash_g, cosmo_flash_b; /* the flash's colour */
extern BattleSpriteSet cosmo_spark_set; /* a spark */
extern BattleSpriteSet cosmo_fire_set; /* the fire left by a rock */
extern BattleDraw cosmo_rock_draw; /* a rock */
extern unsigned char *cosmo_rock_models[4];
extern SVECTOR cosmo_burst_ring_rot;
extern BattleDraw cosmo_burst_ring_draw; /* the ring at the end */
extern SVECTOR cosmo_after_ring_rot;
extern BattleDraw cosmo_after_ring_draw; /* the rings after the burst */
extern short cosmo_column_fade; /* the column's fade */
extern BattleDraw cosmo_column_draw; /* the column */
extern SVECTOR cosmo_column_rot;
extern unsigned char *cosmo_column_models[8];
extern BattleDraw cosmo_burst_draw; /* the burst */
extern SVECTOR cosmo_burst_rot;
extern unsigned char *cosmo_burst_models[8];
extern BattleDraw cosmo_drawn_rock_draw; /* a falling rock */
extern VECTOR cosmo_drawn_rock_scale;
extern SVECTOR cosmo_drawn_rock_rot;
extern BattleDraw cosmo_ball_draw; /* the fire ball */
extern BattleSpriteSet cosmo_glow_set; /* its glow */
extern SVECTOR cosmo_ball_rot;
extern short cosmo_ball_size; /* the fire ball's size */
extern BattleSpriteSet cosmo_swirl_set; /* a spark of the swirl */
extern short cosmo_swirl_size; /* the swirl's size */
extern BattleDraw cosmo_rings_draw; /* a ring of rock */
extern SVECTOR cosmo_rings_turn;
extern VECTOR cosmo_rings_scale;
extern short cosmo_rings_fade; /* the rings' fade */
extern MATRIX cosmo_look; /* the turn from the attacker to the targets */
extern short cosmo_targets; /* the targets */
extern SVECTOR cosmo_middle; /* the targets' middle */
extern unsigned char cosmo_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *cosmo_packet; /* the next free packet */

void cosmo_begin(int targets, int attacker);

unsigned char *cosmo_start(int targets, int attacker)
{
    cosmo_begin(targets, attacker);
    return cosmo_camera;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void cosmo_flip_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];

    cosmo_packet = cosmo_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash over the view as the fire ball lands: white fading to red over 60 frames. */
void cosmo_flash_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(cosmo_flash_r, cosmo_flash_g, cosmo_flash_b);
    if (D_80062D98)
        return;
    if (t->frame < 24) {
        cosmo_flash_g -= 10;
        cosmo_flash_b -= 10;
    }
    cosmo_flash_r -= 4;
    if (++t->frame == 60)
        t->state = -1;
}

/* A spark of the burst (a battle task): its sprites play once. */
void cosmo_spark_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x4000, 0);
    cosmo_spark_set.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&cosmo_spark_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= cosmo_spark_frames)
        t->state = -1;
}

/* The fire a falling rock leaves (a battle task): 8 frames, dimming. */
void cosmo_fire_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2000, 0);
    cosmo_fire_set.frame = t->frame != 0;
    cosmo_fire_set.r = cosmo_fire_set.g = cosmo_fire_set.b = 0x80 - t->frame * 16;
    D_80163C74 = battle_draw_sprite_set(&cosmo_fire_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

/* A rock thrown up by the burst: rises and spins for 10 frames; kinds 0-1 small. */
void cosmo_rock_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;
    SVECTOR r;
    int s;

    s = 0x2000;
    if (t->kind < 2)
        s = 0x800;
    scale.vx = scale.vy = scale.vz = s;
    r.vy = 0;
    r.vx = 0;
    r.vz = t->angle;
    RotMatrix(&r, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    cosmo_rock_draw.model = cosmo_rock_models[t->kind];
    cosmo_packet = battle_draw_part(&cosmo_rock_draw, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 400;
    t->angle += 0x100;
    if (++t->frame == 10)
        t->state = -1;
}

/* The ring of the burst, turned to face the attacker's way: grows for 30 frames. */
void cosmo_burst_ring_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;
    int shade;

    RotMatrixYXZ(&cosmo_burst_ring_rot, &m);
    MulMatrix0(&cosmo_look, &m, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    cosmo_burst_ring_draw.shade = shade;
    cosmo_packet = battle_draw_part(&cosmo_burst_ring_draw, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* A ring after the burst at the targets' middle: grows for 30 frames. */
void cosmo_after_ring_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;
    int shade;

    RotMatrixYXZ(&cosmo_after_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 2000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    cosmo_after_ring_draw.shade = shade;
    cosmo_packet = battle_draw_part(&cosmo_after_ring_draw, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* The column of fire at the fall: a core and an 8-frame flicker, narrowing for 30 frames, fading from frame 22. */
void cosmo_column_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;
    int shade;

    RotMatrixYXZ(&cosmo_column_rot, &m);
    MulMatrix0(&cosmo_look, &m, &m);
    scale.vx = scale.vz = 0x5000 - t->frame * 600;
    scale.vy = 0x4000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    shade = 0x1000 - (cosmo_column_fade << 8);
    cosmo_column_draw.shade = shade;
    cosmo_column_draw.model = cosmo_column_model;
    cosmo_packet = battle_draw_part(&cosmo_column_draw, D_801517C0->ot, 12, cosmo_packet);
    cosmo_column_draw.model = cosmo_column_models[(short)(t->frame % 8)];
    cosmo_packet = battle_draw_part(&cosmo_column_draw, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 22)
        cosmo_column_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* The burst at the targets' middle: 60 frames widening, throwing a rock a frame for 50 and 4 sparks a frame in a
 * growing ring, shaking the camera. */
void cosmo_burst_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    CosmoTask *p;
    MATRIX m, w;
    VECTOR scale;
    short i, a, r;

    RotMatrixYXZ(&cosmo_burst_rot, &m);
    scale.vx = scale.vz = t->frame * 400 + 0x1000;
    scale.vy = 0x7F00;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    cosmo_burst_draw.shade = t->frame * 68;
    cosmo_burst_draw.model = cosmo_burst_models[(short)(t->frame % 8)];
    cosmo_packet = battle_draw_part(&cosmo_burst_draw, D_801517C0->ot, 12, cosmo_packet);
    cosmo_burst_draw.model = cosmo_burst_model;
    cosmo_packet = battle_draw_part(&cosmo_burst_draw, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    r = t->frame * 70 + 400;
    if (t->frame < 50) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_rock_task)];
        a = rand() % 4096;
        p->pos.vx = t->pos.vx + (rsin(a) * r >> 12);
        p->pos.vz = t->pos.vz + (rcos(a) * r >> 12);
        p->pos.vy = 0;
        p->kind = rand() % 4;
        p->angle = rand() % 4096;
    }
    for (i = 0; i < 4; i++) {
        p = (CosmoTask *)&D_801621F0[battle_task60_start(cosmo_spark_task)];
        a = rand() % 4096;
        p->pos.vx = t->pos.vx + (rsin(a) * r >> 12);
        p->pos.vz = t->pos.vz + (rcos(a) * r >> 12);
        p->pos.vy = 0;
    }
    D_801031E8.y += 0x40 - t->frame % 2 * 128;
    if (++t->frame == 60)
        t->state = -1;
}

/* A rock drawn into the fire ball: flies along vel, turned to it, for 9 frames, then leaves fire. */
void cosmo_drawn_rock_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    CosmoTask *p;
    MATRIX m, look, w;

    battle_look_matrix(&t->vel, &look);
    RotMatrixYXZ(&cosmo_drawn_rock_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &cosmo_drawn_rock_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    cosmo_packet = battle_draw_part(&cosmo_drawn_rock_draw, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 9) {
        p = (CosmoTask *)&D_801621F0[battle_task60_start(cosmo_fire_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        t->state = -1;
    }
}

/* The fire ball over the attacker: grows for 120 frames, then shrinks to 150, drawing rocks in from frame 20 to 109. */
void cosmo_ball_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    CosmoTask *p;
    MATRIX m, w;
    VECTOR scale;
    SVECTOR v, r;
    long flag;

    scale.vx = scale.vy = scale.vz = cosmo_ball_size;
    RotMatrixYXZ(&cosmo_ball_rot, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    cosmo_ball_draw.model = cosmo_ball_model;
    cosmo_packet = battle_draw_part(&cosmo_ball_draw, D_801517C0->ot, 12, cosmo_packet);
    cosmo_ball_draw.model = cosmo_ball_model2;
    cosmo_packet = battle_draw_part(&cosmo_ball_draw, D_801517C0->ot, 12, cosmo_packet);
    battle_place_scaled(&t->pos, cosmo_ball_size, 0);
    cosmo_glow_set.frame = t->frame % 2;
    cosmo_packet = battle_draw_sprite_set(&cosmo_glow_set, D_801517C0->ot, 12, cosmo_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 20 && t->frame < 110) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_drawn_rock_task)];
        v.vx = 0;
        v.vy = 0;
        v.vz = 4000;
        r.vx = rand() % 4096;
        r.vy = rand() % 4096;
        r.vz = 0;
        RotMatrixYXZ(&r, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        p->pos.vx = t->pos.vx + v.vx;
        p->pos.vy = t->pos.vy + v.vy;
        p->pos.vz = t->pos.vz + v.vz;
        p->vel.vx = -v.vx / 10;
        p->vel.vy = -v.vy / 10;
        p->vel.vz = -v.vz / 10;
    }
    if (t->frame < 120)
        cosmo_ball_size += 0x40;
    else
        cosmo_ball_size -= 0x100;
    if (++t->frame == 150)
        t->state = -1;
}

/* The swirl of sparks round the fire ball: three tilted rings of 16, spinning, 120 frames. */
void cosmo_swirl_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    MATRIX m, unused;
    VECTOR scale;
    SVECTOR v, r;
    long flag;
    short i, j, turn;
    int a;

    scale.vx = scale.vy = scale.vz = cosmo_swirl_size;
    turn = t->frame * 128;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 16; j++) {
            a = (j << 8) + turn;
            v.vx = (unsigned)(rcos(a) * 75) >> 9;
            v.vy = (unsigned)(rsin(a) * 75) >> 9;
            v.vz = 0;
            r.vx = t->frame * 64;
            r.vy = i * 0x555;
            r.vz = 0;
            RotMatrix(&r, &m);
            ScaleMatrix(&m, &scale);
            m.t[0] = t->pos.vx;
            m.t[1] = t->pos.vy;
            m.t[2] = t->pos.vz;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &v, &flag);
            battle_place_scaled(&v, 0x1000, 0);
            cosmo_packet = battle_draw_sprite_set(&cosmo_swirl_set, D_801517C0->ot, 12, cosmo_packet);
        }
    }
    if (D_80062D98)
        return;
    if (t->frame < 40)
        cosmo_swirl_size += 0x80;
    else
        cosmo_swirl_size -= 0x48;
    if (++t->frame == 120)
        t->state = -1;
}

/* The three rings of rock round the fire ball: spin and shrink for 120 frames, fading in over 16. */
void cosmo_rings_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    MATRIX turn, m, w;
    VECTOR scale;
    SVECTOR v, unused, r;
    long flag;
    short i;
    int shade;

    SetFarColor(0, 0, 0);
    shade = 0x1000 - (cosmo_rings_fade << 8);
    cosmo_rings_draw.shade = shade;
    for (i = 0; i < 3; i++) {
        scale.vx = scale.vy = scale.vz = 0x1000 - t->frame * 40;
        v.vx = 0;
        v.vy = 0;
        v.vz = (i - 1) * 800;
        r.vz = 0;
        r.vy = t->frame * 16 + 0x400;
        r.vx = t->frame * 16;
        RotMatrixYXZ(&r, &m);
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        cosmo_rings_turn.vy = t->frame * ((i << 4) + 0x30);
        RotMatrix(&cosmo_rings_turn, &turn);
        r.vz = 0;
        r.vy = t->frame * 16 + 0x400;
        r.vx = t->frame * 16;
        RotMatrixYXZ(&r, &m);
        MulMatrix0(&m, &turn, &m);
        scale.vx = scale.vy = scale.vz = 0x7F00 - t->frame * 270;
        ScaleMatrix(&m, &scale);
        if (i != 1)
            ScaleMatrix(&m, &cosmo_rings_scale);
        m.t[0] = v.vx;
        m.t[1] = v.vy;
        m.t[2] = v.vz;
        CompMatrix(&D_800FA63C.m, &m, &w);
        SetRotMatrix(&w);
        SetTransMatrix(&w);
        cosmo_packet = battle_draw_part(&cosmo_rings_draw, D_801517C0->ot, 12, cosmo_packet);
    }
    if (D_80062D98)
        return;
    if (t->frame < 16)
        cosmo_rings_fade++;
    if (++t->frame == 120)
        t->state = -1;
}

/* The effect: the rings (20), the swirl (50), the fall (140, 170), the burst rings (170-199), the hits (230); ends at 250. */
void cosmo_main_task(void)
{
    CosmoTask *t = (CosmoTask *)&D_80162978[D_8015169C];
    CosmoTask *p;
    MATRIX unused; /* the game's frame has 48 bytes no code uses */
    VECTOR unused2;
    short i;

    if (D_80062D98)
        return;
    if (t->frame == 20) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_rings_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        if (t->frame == 20) {
            p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_ball_task)];
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
        }
    }
    if (t->frame == 50) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_swirl_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
    }
    if (t->frame == 135) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_burst_ring_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
    }
    if (t->frame >= 170 && t->frame < 200 && !(short)(t->frame % 5)) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_after_ring_task)];
        p->pos.vx = cosmo_middle.vx;
        p->pos.vy = cosmo_middle.vy;
        p->pos.vz = cosmo_middle.vz;
    }
    if (t->frame == 140) {
        p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_column_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(&p->pos);
        snd_request.arg[1] = 0x182;
        snd_submit_request();
    }
    if (t->frame == 170) {
        battle_task_start(cosmo_flash_task);
        if (t->frame == 170) {
            p = (CosmoTask *)&D_80162978[battle_task_start(cosmo_burst_task)];
            p->pos.vx = cosmo_middle.vx;
            p->pos.vy = cosmo_middle.vy;
            p->pos.vz = cosmo_middle.vz;
            snd_request.id = 0x28;
            snd_request.arg[0] = battle_pan_of(&p->pos);
            snd_request.arg[1] = 0x20D;
            snd_submit_request();
            snd_request.id = 0x29;
            snd_request.arg[0] = battle_pan_of(&p->pos);
            snd_request.arg[1] = 0x25A;
            snd_submit_request();
        }
    }
    if (t->frame == 230)
        for (i = 0; i < 10; i++)
            if ((cosmo_targets >> i) & 1)
                battle_queue_target_hit(i);
    if (++t->frame == 250) {
        battle_ease_start(0, 12);
        D_800FAFDC = 0;
        t->state = -1;
    }
}

void cosmo_begin(int targets, int attacker)
{
    CosmoTask *t;
    SVECTOR d;

    battle_task_start(cosmo_flip_task);
    cosmo_targets = targets;
    battle_targets_middle(targets, &cosmo_middle);
    t = (CosmoTask *)&D_80162978[battle_task_start(cosmo_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[10], &t->pos);
    t->pos.vy -= 1000;
    d.vx = cosmo_middle.vx - t->pos.vx;
    d.vy = 0;
    d.vz = cosmo_middle.vz - t->pos.vz;
    battle_look_matrix(&d, &cosmo_look);
    t->attacker = attacker;
    battle_queue_tim(cosmo_texture, 0, 0, 0);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 16);
    snd_request.id = 0x28;
    snd_request.arg[0] = battle_pan_of(&t->pos);
    snd_request.arg[1] = 0x128;
    snd_submit_request();
    snd_request.id = 0x29;
    snd_request.arg[0] = battle_pan_of(&t->pos);
    snd_request.arg[1] = 0x1AA;
    snd_submit_request();
    D_800FAFDC = 1;
}
