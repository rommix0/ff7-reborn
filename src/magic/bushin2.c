/* MAGIC/BUSHIN2.BIN: the attacker charges in, spins up a pillar of light rings and a burst of shards, then dashes from
 * target to target for 15 blows on the frames of a table, each with a trail on its weapon, a hit, sparks, shock rings and
 * a coloured screen flash; the 15th is a cross of four slashes. A pool of 200 streaks of its own (not BATTLE.X's tasks)
 * flies past the camera meanwhile. The second packet buffer is the file's own TIM, once it is in VRAM.
 * Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* Every task of this file: what pos, v, x14, scale and x1A hold differs by task. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;      /* a turn, a direction or a step */
    short x14;      /* an angle, a divisor or a length */
    short x16;
    short scale;
    short x1A;      /* a shade or a growing scale */
    short actor;
    short x1E;
} Bushin2Task;
#define TASK(i) ((Bushin2Task *)&D_80162978[i])

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Bushin2Sprites;

/* A POLY_FT4 as the ring writes it. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad2;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad3;
} Bushin2Quad;

/* an actor's place and turn, as the game reaches them */
#define POS(a) (&D_801518E4[a].node.pos)
#define ROT(a) (&D_801518E4[a].node.rot)

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's far colour */
extern short D_800F5B74; /* battle_scene.c's eased value */
extern unsigned char D_800F8380;
extern unsigned char D_800FAFDC;
extern unsigned char D_801517F0[]; /* by hit: the actor */
extern unsigned char D_800FA6E0[10][64]; /* by actor: what battle_trail follows */
extern void *D_80163C74;

int rand(void);
int rsin(int a);
int rcos(int a);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(int x, int y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Bushin2Sprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */
void battle_trail(int bone, int length, unsigned int rgb, int fade, int frames);
BattleHitRequest *battle_new_hit_request(int kind);
int battle_pan_of(SVECTOR *v);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);

extern unsigned char bushin2_tim[]; /* the TIM, then the second packet buffer */
extern unsigned char bushin2_handed_back[]; /* what the entry hands BATTLE.X */
extern int bushin2_spark_frames; /* frames of the spark flipbook */
extern int bushin2_dust_frames; /* frames of the dust flipbook */
extern short bushin2_done; /* set when the director ends: the streaks stop */
extern void *bushin2_packet_buffers[2]; /* the packet buffers */
extern BattleDraw bushin2_slash_draw; /* the slash */
extern BattleDraw bushin2_cross_draw; /* the cross slash */
extern BattleDraw bushin2_shard_draw; /* a shard */
extern VECTOR bushin2_shard_scale;
extern BattleDraw bushin2_charge_spark_draw; /* a spark of the charge */
extern VECTOR bushin2_charge_spark_scale;
extern SVECTOR bushin2_charge_spark_turn;
extern BattleDraw bushin2_run_spark_draw; /* a spark of the run */
extern VECTOR bushin2_run_spark_scale;
extern SVECTOR bushin2_run_spark_turn;
extern BattleDraw bushin2_streak_draw; /* a streak */
extern VECTOR bushin2_streak_scale;
extern short bushin2_halo_level; /* the halo's brightness */
extern Bushin2Sprites bushin2_halo; /* the halo */
extern BattleDraw bushin2_charge_draw; /* the charge's glow */
extern int bushin2_charge_count; /* counts the glow's shrinking frames; nothing reads it */
extern BattleDraw bushin2_flash_draw; /* a hit's flash */
extern Bushin2Sprites bushin2_dust_sprites; /* dust */
extern Bushin2Sprites bushin2_spark_sprites; /* a hit's spark */
extern SVECTOR bushin2_ring_turn; /* the rings' turn */
extern VECTOR bushin2_ring_scale; /* the rings' scale */
extern int bushin2_ring_grey; /* the rings' grey */
extern BattleDraw bushin2_whirl_draw; /* the whirl at the attacker */
extern SVECTOR bushin2_whirl_turn;
extern VECTOR bushin2_whirl_scale;
extern BattleDraw bushin2_shock_draw; /* a shock ring at a target */
extern SVECTOR bushin2_shock_turn;
extern VECTOR bushin2_shock_scale;
extern BattleDraw bushin2_run_draw; /* the run's glow */
extern short bushin2_run_shade; /* its shade */
extern short bushin2_white_level; /* the white flash's level */
extern short bushin2_dash_frames[16]; /* the frame each dash starts on, and the end of the last */
extern short bushin2_blow_frames[16]; /* the frame each blow lands on */
extern short bushin2_slash_scales[16]; /* by blow: the slash's scale ([14] the cross's) */
extern short bushin2_slash_rolls[16]; /* by blow: the slash's roll, -1 upright */
extern short bushin2_spark_scales[16]; /* by blow: the spark's scale */
extern short bushin2_spark_counts[16]; /* by blow: how many sparks */
extern short bushin2_shard_counts[16]; /* by blow: half the shards ([14] all of the cross's) */
extern short bushin2_shock_scales[16]; /* by blow: the shock ring's scale, 0 none */
extern unsigned char bushin2_screen_colours[][6]; /* by blow: the screen's colour (r, g, b a short each) */
extern short bushin2_blow; /* the blow */
extern short bushin2_blow_wait; /* frames to the blow's hit */
extern MATRIX bushin2_matrix;
extern SVECTOR bushin2_target_pos; /* the target's place */
extern SVECTOR bushin2_land_pos; /* where the attacker lands */
extern short bushin2_land_side; /* the side it lands on */
extern short bushin2_target; /* the target */
extern void *bushin2_packet; /* the next free packet */
extern short bushin2_targets; /* the targets */
extern short bushin2_attacker; /* the attacker */
extern SVECTOR bushin2_targets_middle; /* the targets' middle */
extern Bushin2Task bushin2_streaks[200]; /* the streaks */
extern short bushin2_streak; /* the streak running */

void bushin2_begin(int targets, int attacker);
void bushin2_streak_task(void);
void bushin2_director_task(void);
void bushin2_streaks_task(void);
void bushin2_streaks_start(void);
short bushin2_new_streak(void);

void *bushin2_start(int targets, int attacker)
{
    bushin2_begin(targets, attacker);
    return bushin2_handed_back;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void bushin2_flip_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);

    bushin2_packet = bushin2_packet_buffers[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

MATRIX *bushin2_place_turned(SVECTOR *pos, SVECTOR *rot, short scale)
{
    VECTOR s;

    RotMatrixYXZ(rot, &bushin2_matrix);
    s.vx = s.vy = s.vz = scale;
    ScaleMatrix(&bushin2_matrix, &s);
    bushin2_matrix.t[0] = pos->vx;
    bushin2_matrix.t[1] = pos->vy;
    bushin2_matrix.t[2] = pos->vz;
    SetRotMatrix(&bushin2_matrix);
    SetTransMatrix(&bushin2_matrix);
    return &bushin2_matrix;
}

/* A slash: its scale grows to 100 in steps of x14ths. */
void bushin2_slash_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w;
    VECTOR s;

    RotMatrix(&t->v, &m);
    s.vx = s.vy = s.vz = t->scale * t->x1A / 100;
    ScaleMatrix(&m, &s);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    bushin2_slash_draw.shade = t->frame * 409;
    bushin2_packet = battle_draw_part(&bushin2_slash_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    t->x1A += (100 - t->x1A) / t->x14;
    if (++t->frame == 10)
        t->state = -1;
}

/* A stroke of the cross. */
void bushin2_cross_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w;
    VECTOR s;

    RotMatrix(&t->v, &m);
    s.vx = s.vy = s.vz = t->scale * t->x1A / 150;
    ScaleMatrix(&m, &s);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    bushin2_cross_draw.shade = t->frame * 273;
    D_80163C74 = battle_draw_part(&bushin2_cross_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->x1A += (150 - t->x1A) / t->x14;
    if (++t->frame == 15)
        t->state = -1;
}

/* A shard flying along v, stretched and shrunk again over its 10 frames. */
void bushin2_shard_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w;

    battle_look_matrix(&t->v, &m);
    bushin2_shard_scale.vz = rsin(t->frame * 204) * t->scale >> 12;
    ScaleMatrix(&m, &bushin2_shard_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    bushin2_packet = battle_draw_part(&bushin2_shard_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == 10)
        t->state = -1;
}

/* A spark of the charge, facing the camera at roll x14. */
void bushin2_charge_spark_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w; /* w unused */
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    bushin2_charge_spark_turn.vz = t->x14;
    RotMatrixYXZ(&bushin2_charge_spark_turn, &m);
    bushin2_charge_spark_scale.vx = rsin(t->frame << 8) * 0x7F00 >> 12;
    ScaleMatrix(&m, &bushin2_charge_spark_scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    bushin2_packet = battle_draw_part(&bushin2_charge_spark_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

/* A spark of the run: turning, fading. */
void bushin2_run_spark_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w; /* w unused */
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    bushin2_run_spark_turn.vz = t->x14;
    RotMatrixYXZ(&bushin2_run_spark_turn, &m);
    bushin2_run_spark_scale.vx = rsin(t->frame << 8) * 0x7F00 >> 12;
    bushin2_run_spark_scale.vy = t->scale;
    ScaleMatrix(&m, &bushin2_run_spark_scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    bushin2_run_spark_draw.shade = 0x1000 - (rsin(t->frame << 8) * 0x1000 >> 12);
    bushin2_packet = battle_draw_part(&bushin2_run_spark_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    t->x14 += 0x60;
    if (++t->frame == 8)
        t->state = -1;
}

/* A streak of the pool (bushin2_streak the one running), drawn on a screen centre of its own. */
void bushin2_streak_task(void)
{
    Bushin2Task *t = &bushin2_streaks[bushin2_streak];
    MATRIX m, look;
    SVECTOR rot;
    long x, y;

    ReadGeomOffset(&x, &y);
    SetGeomOffset(160, 90);
    battle_look_matrix(&t->v, &look);
    rot.vx = -0x400;
    rot.vy = t->x14 + 0x400;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    MulMatrix0(&look, &m, &m);
    bushin2_streak_scale.vy = t->scale;
    ScaleMatrix(&m, &bushin2_streak_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    bushin2_packet = battle_draw_part(&bushin2_streak_draw, D_801517C0->tail, 1, bushin2_packet);
    SetGeomOffset(x, y);
    if (D_80062D98)
        return;
    t->pos.vz += t->v.vz;
    if (++t->frame == 12)
        t->state = -1;
}

/* The halo behind the attacker, two layers turning apart, brightening; it throws streaks at the camera. */
void bushin2_halo_task(void)
{
    MATRIX m; /* unused */
    SVECTOR rot = { 0, 0, 0 };
    Bushin2Task *t = TASK(D_8015169C);
    Bushin2Task *s;
    int i, angle, dist;
    short n;

    rot.vz = -t->frame * 32;
    bushin2_place_turned(&t->pos, &rot, 0x4000);
    bushin2_halo.r = bushin2_halo.g = bushin2_halo.b = bushin2_halo_level * 8;
    bushin2_packet = battle_draw_sprite_set(&bushin2_halo, D_801517C0->tail, 1, bushin2_packet);
    rot.vz = t->frame * 32;
    bushin2_place_turned(&t->pos, &rot, 0x3000);
    bushin2_halo.r = bushin2_halo.g = bushin2_halo.b = bushin2_halo_level * 8;
    bushin2_packet = battle_draw_sprite_set(&bushin2_halo, D_801517C0->tail, 1, bushin2_packet);
    if (D_80062D98)
        return;
    n = 8 - (rsin(t->frame * 14 + 0x400) * 8 >> 12);
    for (i = 0; i < n; i++) {
        s = &bushin2_streaks[bushin2_new_streak()];
        s->pos.vz = 14000;
        s->pos.vx = 0;
        s->pos.vy = 0;
        s->v.vz = -1200;
        s->scale = t->frame * 120 + 0x800;
        s->x14 = angle = rand() % 4096;
        dist = rand() % 500 + 500;
        s->pos.vx += rcos(angle) * dist >> 12;
        s->pos.vy += rsin(angle) * dist >> 12;
    }
    if (t->frame < 16)
        bushin2_halo_level++;
    if (++t->frame == 85)
        t->state = -1;
}

/* The glow at the attacker's weapon as it charges: it shrinks, throws sparks, then shrinks away. */
void bushin2_charge_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    Bushin2Task *s;
    MATRIX m, w; /* unused */
    SVECTOR pos;

    battle_bone_position(bushin2_attacker, D_801518E4[bushin2_attacker].bone[6], &pos);
    pos.vy -= 700;
    battle_place_scaled(&pos, t->scale, 200);
    SetFarColor(0, 0, 0);
    bushin2_packet = battle_draw_part(&bushin2_charge_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 10) {
        t->scale = t->scale * 192 / 256;
        bushin2_charge_count++;
    } else if (t->frame < 28) {
        s = TASK(battle_task_start(bushin2_charge_spark_task));
        s->pos.vx = pos.vx;
        s->pos.vy = pos.vy;
        s->pos.vz = pos.vz;
        s->x14 = rand() % 4096;
    }
    if (t->frame >= 32)
        t->scale = t->scale * 224 / 256;
    if (++t->frame == 40)
        t->state = -1;
}

/* A hit's flash: it swells for two frames, then fades. */
void bushin2_flash_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w; /* unused */

    battle_place_scaled(&t->pos, t->scale, 0);
    SetFarColor(0, 0, 0);
    bushin2_flash_draw.shade = t->x1A;
    bushin2_packet = battle_draw_part(&bushin2_flash_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 2)
        t->scale += 0x2000;
    if (t->frame >= 2)
        t->x1A += 0x2A8;
    if (++t->frame == 8)
        t->state = -1;
}

/* A puff of dust drifting along v, slowing. */
void bushin2_dust_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, t->scale, 0);
    bushin2_dust_sprites.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&bushin2_dust_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->v.vx = t->v.vx * 192 / 256;
    t->v.vy = t->v.vy * 192 / 256;
    t->v.vz = t->v.vz * 192 / 256;
    if (++t->frame == bushin2_dust_frames)
        t->state = -1;
}

/* n puffs of dust at pos, flying out at speed on a random heading, rising by rise. */
void bushin2_dust(SVECTOR *pos, short speed, short rise, short n)
{
    Bushin2Task *t;
    short i, angle;

    for (i = 0; i < n; i++) {
        t = TASK(battle_task_start(bushin2_dust_task));
        t->pos.vx = pos->vx;
        t->pos.vy = pos->vy;
        t->pos.vz = pos->vz;
        angle = rand() % 4096;
        t->v.vx = rsin(angle) * speed >> 12;
        t->v.vz = rcos(angle) * speed >> 12;
        t->scale = rand() % 0x1800 + 0x1000;
        t->v.vy = rise;
    }
}

/* A hit's spark. */
void bushin2_spark_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, t->scale, 0);
    bushin2_spark_sprites.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&bushin2_spark_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == bushin2_spark_frames)
        t->state = -1;
}

/* A spark a frame at random about the target's hit bone, for x14 frames. */
void bushin2_sparks_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    Bushin2Task *s;
    short size;

    if (D_80062D98)
        return;
    s = TASK(battle_task_start(bushin2_spark_task));
    battle_bone_position(t->actor, D_801518E4[t->actor].bone[0], &s->pos);
    size = D_801518E4[t->actor].size;
    s->pos.vx += rand() % size * 2 - size;
    s->pos.vy += rand() % size * 2 - size;
    s->pos.vz += rand() % size * 2 - size;
    s->scale = t->scale;
    if (++t->frame == t->x14)
        t->state = -1;
}

/* A ring of light 400 high in 32 quads, grey grey, under the GTE's matrix. */
void bushin2_draw_ring(short grey)
{
    SVECTOR v[4];
    long p, flag;
    unsigned short tpage, clut;
    unsigned int rgb;
    Bushin2Quad *q;
    short i;
    int z;
    unsigned char u;

    tpage = GetTPage(0, 1, 0x340, 0);
    clut = GetClut(0x80, 0x1E5);
    rgb = grey | grey << 8 | grey << 16;
    q = bushin2_packet;
    for (i = 0; i < 32; i++) {
        v[0].vx = v[2].vx = rsin(i * 128) * 25 >> 10;
        v[0].vz = v[2].vz = rcos(i * 128) * 25 >> 10;
        v[1].vx = v[3].vx = rsin((i + 1) * 128) * 25 >> 10;
        v[1].vz = v[3].vz = rcos((i + 1) * 128) * 25 >> 10;
        v[0].vy = v[1].vy = -400;
        v[2].vy = v[3].vy = 0;
        z = RotTransPers4(&v[0], &v[1], &v[2], &v[3], (long *)&q->x0, (long *)&q->x1, (long *)&q->x2,
                          (long *)&q->x3, &p, &flag);
        if (z <= 0)
            continue;
        q->tag = 0x9000000;
        q->rgbc = rgb | 0x2E000000;
        q->u1 = i * 8 + 8;
        u = i * 8 + 8;
        q->u0 = q->u2 = i * 8;
        /* the last quad's right edge wraps to 0: stretch it to the texture's edge */
        if (!q->u1)
            u = 255;
        q->v0 = q->v1 = 0x80;
        q->u1 = q->u3 = u;
        q->v2 = q->v3 = 0xFF;
        q->tpage = tpage;
        q->clut = clut;
        addPrim(&D_801517C0->ot[z >> 2], q);
        q++;
    }
    bushin2_packet = q;
}

/* The pillar: two rings at the attacker turning at different speeds, rising, throwing dust, then fading. */
void bushin2_pillar_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w;

    bushin2_ring_turn.vy = t->frame * 128;
    RotMatrix(&bushin2_ring_turn, &m);
    bushin2_ring_scale.vx = bushin2_ring_scale.vz = 0x6000;
    ScaleMatrix(&m, &bushin2_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    bushin2_draw_ring(bushin2_ring_grey);
    bushin2_ring_turn.vy = t->frame * 196;
    RotMatrix(&bushin2_ring_turn, &m);
    bushin2_ring_scale.vx = bushin2_ring_scale.vz = 0x7000;
    ScaleMatrix(&m, &bushin2_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    bushin2_draw_ring(bushin2_ring_grey);
    if (D_80062D98)
        return;
    if (t->frame < 20)
        bushin2_ring_scale.vy += (20 - t->frame) * 100;
    if (t->frame < 48)
        bushin2_dust(&t->pos, 600, -100, 4);
    if (t->frame >= 52)
        bushin2_ring_grey -= 16;
    if (++t->frame == 60)
        t->state = -1;
}

/* The whirl at the attacker as it sets off. */
void bushin2_whirl_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w;

    bushin2_whirl_turn.vy = t->frame * 128;
    RotMatrix(&bushin2_whirl_turn, &m);
    bushin2_whirl_scale.vx = bushin2_whirl_scale.vz = rsin(t->frame << 6) * 0x7F00 >> 12;
    ScaleMatrix(&m, &bushin2_whirl_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    bushin2_whirl_draw.shade = (unsigned int)rsin(t->frame << 7) >> 5;
    bushin2_packet = battle_draw_part(&bushin2_whirl_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    bushin2_dust(&t->pos, 600, -100, 1);
    if (++t->frame == 16)
        t->state = -1;
}

/* A shock ring at a target's feet. */
void bushin2_shock_ring_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    MATRIX m, w;

    bushin2_shock_turn.vy = t->frame * 128;
    RotMatrix(&bushin2_shock_turn, &m);
    bushin2_shock_scale.vx = bushin2_shock_scale.vz = rsin(t->frame << 6) * t->scale >> 12;
    ScaleMatrix(&m, &bushin2_shock_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    bushin2_shock_draw.shade = t->frame * 256;
    bushin2_packet = battle_draw_part(&bushin2_shock_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 16)
        t->state = -1;
}

/* The glow at the attacker's weapon for the last run, on the side it faces: it grows, throws sparks, then swells away. */
void bushin2_run_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    Bushin2Task *s;
    MATRIX m, w; /* unused */
    SVECTOR pos;
    int z;

    battle_bone_position(bushin2_attacker, D_801518E4[bushin2_attacker].bone[6], &pos);
    z = pos.vz;
    if (!D_801518E4[bushin2_attacker].node.rot.vy)
        z += 500;
    else
        z -= 500;
    pos.vz = z;
    pos.vy += 700;
    battle_place_scaled(&pos, t->scale, 200);
    SetFarColor(0, 0, 0);
    bushin2_run_draw.shade = bushin2_run_shade;
    bushin2_packet = battle_draw_part(&bushin2_run_draw, D_801517C0->ot, 12, bushin2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 10)
        t->scale += (short)(10 - t->frame) * 20;
    if (t->frame < 28) {
        s = TASK(battle_task_start(bushin2_run_spark_task));
        s->pos.vx = pos.vx;
        s->pos.vy = pos.vy;
        s->pos.vz = pos.vz;
        s->x14 = rand() % 4096;
        s->scale = rand() % 4096 + 0x2000;
    }
    if (t->frame >= 32) {
        t->scale += (short)(40 - t->frame) * 200;
        bushin2_run_shade += 0x200;
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A white flash over the view, up and down again over 20 frames. */
void bushin2_white_flash_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);

    D_80163C74 = battle_flash_view(bushin2_white_level, bushin2_white_level, bushin2_white_level);
    if (D_80062D98)
        return;
    bushin2_white_level = rsin(t->frame * 102) * 384 >> 12;
    bushin2_white_level = bushin2_white_level < 256 ? bushin2_white_level : 255;
    if (++t->frame == 20)
        t->state = -1;
}

/* The director: frame by frame, the charge, the pillar, the halo and the 15 blows (one per entry of bushin2_dash_frames, 42
 * frames in). Each blow lands the attacker beside its target, drags a trail and, when it lands, queues the hit with
 * sparks, a slash, shards, a shock ring, a flash and sounds 0x13C and 0x1B; the 15th is the cross with 0x285 and 0x22A. */
/* One spot: the shards' count n is kept in a register and sign-extended at each test of the loop, which this C hoists
 * (so t sits in s4, not s5); a dozen loop and type forms tried. */
#ifdef NON_MATCHING
void bushin2_director_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    Bushin2Task *s;
    BattleHitRequest *hit;
    MATRIX m;
    SVECTOR rot;
    SVECTOR pos;
    long flag;
    short i, n, dist; /* dist also the slash's roll and the ring's scale */
    int step, a;

    if (D_80062D98)
        return;
    if (t->frame >= 0x45 && t->frame < 0x48) {
        D_801518E4[bushin2_attacker].node.pos.vx += t->v.vx;
        D_801518E4[bushin2_attacker].node.pos.vz += t->v.vz;
        bushin2_dust(POS(bushin2_attacker), 200, -100, 2);
    }
    if (t->frame == 0x45) {
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
        snd_request.arg[1] = 0x1A;
        snd_submit_request();
    }
    if (t->frame == 0x12 || t->frame == 0xB9 || t->frame == 0xF5)
        D_80151200[bushin2_attacker].flagsC |= 2;
    if (t->frame == 0x3C || t->frame == 0xEB || t->frame == 0x10E)
        D_80151200[bushin2_attacker].flagsC &= ~3;
    if (!t->frame) {
        s = TASK(battle_task_start(bushin2_pillar_task));
        battle_bone_position(bushin2_attacker, D_801518E4[bushin2_attacker].bone[0], &s->pos);
        s->pos.vy = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
        snd_request.arg[1] = 0x28E;
        snd_submit_request();
    }
    if (t->frame == 0x14) {
        TASK(battle_task_start(bushin2_charge_task))->scale = 0x6000;
        snd_request.id = 0x29;
        snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
        snd_request.arg[1] = 0x188;
        snd_submit_request();
    }
    if (t->frame == 0x1E) {
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
        snd_request.arg[1] = 0;
        snd_submit_request();
    }
    if (t->frame == 0xB9) {
        TASK(battle_task_start(bushin2_run_task))->scale = 0x80;
        if (t->frame == 0xB9) {
            snd_request.id = 0x28;
            snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
            snd_request.arg[1] = 0x241;
            snd_submit_request();
        }
    }
    if (t->frame == 0xDB) {
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
        snd_request.arg[1] = 0x189;
        snd_submit_request();
    }
    if (t->frame == 0xAB) {
        s = TASK(battle_task_start(bushin2_whirl_task));
        battle_bone_position(bushin2_attacker, D_801518E4[bushin2_attacker].bone[0], &s->pos);
        s->pos.vy = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(POS(bushin2_attacker));
        snd_request.arg[1] = 0x30;
        snd_submit_request();
    }
    if (t->frame >= 0xAB && t->frame < 0xB5) {
        battle_bone_position(bushin2_attacker, D_801518E4[bushin2_attacker].bone[11], &pos);
        bushin2_dust(&pos, 100, 100, 1);
    }
    if (t->frame == 0xA9) {
        s = TASK(battle_task_start(bushin2_halo_task));
        s->pos.vx = 0;
        s->pos.vy = -1000;
        s->pos.vz = 16000;
    }
    if (t->frame == 0xFA)
        battle_task_start(bushin2_white_flash_task);
    if (bushin2_blow < 15 && t->frame == bushin2_dash_frames[bushin2_blow] + 42) {
        bushin2_target = D_801517F0[bushin2_blow];
        bushin2_target_pos.vx = POS(bushin2_target)->vx;
        bushin2_target_pos.vy = POS(bushin2_target)->vy;
        bushin2_target_pos.vz = POS(bushin2_target)->vz;
        if (bushin2_target_pos.vz < t->pos.vz)
            bushin2_land_side = 0;
        else
            bushin2_land_side = 0x800;
        dist = D_801518E4[bushin2_target].size + 1500;
        bushin2_land_pos.vx = bushin2_target_pos.vx + (rsin(bushin2_land_side) * dist >> 12);
        bushin2_land_pos.vy = 0;
        bushin2_land_pos.vz = bushin2_target_pos.vz + (rcos(bushin2_land_side) * dist >> 12);
        POS(bushin2_attacker)->vx = bushin2_land_pos.vx;
        POS(bushin2_attacker)->vy = bushin2_land_pos.vy;
        POS(bushin2_attacker)->vz = bushin2_land_pos.vz;
        ROT(bushin2_attacker)->vx = 0;
        ROT(bushin2_attacker)->vz = 0;
        ROT(bushin2_attacker)->vy = bushin2_land_side;
        bushin2_blow_wait = bushin2_blow_frames[bushin2_blow] - bushin2_dash_frames[bushin2_blow];
        battle_trail((int)D_800FA6E0[bushin2_attacker], 800, 0x208020, 4,
                     bushin2_dash_frames[bushin2_blow + 1] - bushin2_dash_frames[bushin2_blow]);
        battle_bone_position(bushin2_attacker, D_801518E4[bushin2_attacker].bone[11], &pos);
        bushin2_dust(&pos, 200, -100, 4);
    }
    if (bushin2_blow_wait > 0 && !--bushin2_blow_wait) {
        hit = battle_new_hit_request(10);
        hit->actor = bushin2_target;
        hit->x10 = bushin2_blow;
        s = TASK(battle_task_start(bushin2_sparks_task));
        s->actor = bushin2_target;
        s->scale = bushin2_spark_scales[bushin2_blow];
        s->x14 = bushin2_spark_counts[bushin2_blow];
        if (bushin2_blow != 14) {
            s = TASK(battle_task_start(bushin2_slash_task));
            battle_bone_position(bushin2_target, D_801518E4[bushin2_target].bone[0], &s->pos);
            dist = bushin2_slash_rolls[bushin2_blow];
            if (dist == -1) {
                rot.vx = 0x400;
                rot.vy = 0;
                rot.vz = 0;
            } else {
                rot.vx = 0;
                rot.vz = dist;
                rot.vy = bushin2_land_side;
            }
            s->v.vx = rot.vx;
            s->v.vy = rot.vy;
            s->v.vz = rot.vz;
            s->scale = bushin2_slash_scales[bushin2_blow];
            s->x1A = 0;
            s->x14 = 4;
            n = bushin2_shard_counts[bushin2_blow];
            if (n > 0) {
                n *= 2;
                step = 0x1000 / n;
                for (i = 0; i < n; i++) {
                    dist = rand() % 200 + 200;
                    s = TASK(battle_task_start(bushin2_shard_task));
                    battle_bone_position(bushin2_target, D_801518E4[bushin2_target].bone[0], &s->pos);
                    a = i * step;
                    pos.vx = rsin(a) * dist >> 12;
                    pos.vy = 0;
                    pos.vz = rcos(a) * dist >> 12;
                    RotMatrix(&rot, &m);
                    m.t[0] = m.t[1] = m.t[2] = 0;
                    SetRotMatrix(&m);
                    SetTransMatrix(&m);
                    RotTransSV(&pos, &s->v, &flag);
                    s->scale = rand() % 0x6000 + 0x2000;
                }
            }
            dist = bushin2_shock_scales[bushin2_blow];
            if (dist > 0) {
                s = TASK(battle_task_start(bushin2_shock_ring_task));
                battle_bone_position(bushin2_target, D_801518E4[bushin2_target].bone[0], &s->pos);
                s->pos.vy = 0;
                s->scale = dist;
            }
            if (bushin2_blow < 14) {
                if (bushin2_blow == 13) {
                    D_800F8380 |= 7;
                } else {
                    D_800F5B70 = bushin2_screen_colours[bushin2_blow][0];
                    D_800F5B71 = bushin2_screen_colours[bushin2_blow][2];
                    D_800F5B72 = bushin2_screen_colours[bushin2_blow][4];
                }
            }
            snd_request.id = 0x28;
            snd_request.arg[0] = battle_pan_of(&D_801518E4[bushin2_attacker].node.pos);
            snd_request.arg[1] = 0x13C;
            snd_submit_request();
            snd_request.id = 0x29;
            snd_request.arg[0] = battle_pan_of(&D_801518E4[bushin2_attacker].node.pos);
            snd_request.arg[1] = 0x1B;
            snd_submit_request();
        } else {
            SVECTOR unused;

            for (i = 0; i < 4; i++) {
                s = TASK(battle_task_start(bushin2_cross_task));
                battle_bone_position(bushin2_target, D_801518E4[bushin2_target].bone[0], &s->pos);
                s->v.vz = i * 512;
                s->v.vx = 0;
                s->v.vy = 0;
                s->scale = bushin2_slash_scales[14];
                s->x1A = 0;
                s->x14 = 6;
            }
            for (i = 0; i < bushin2_shard_counts[14]; i++) {
                s = TASK(battle_task_start(bushin2_shard_task));
                battle_bone_position(bushin2_target, D_801518E4[bushin2_target].bone[0], &s->pos);
                pos.vx = 0;
                pos.vy = 0;
                pos.vz = rand() % 200 + 400;
                rot.vx = rand() % 4096;
                rot.vy = rand() % 4096;
                rot.vz = 0;
                RotMatrix(&rot, &m);
                m.t[0] = m.t[1] = m.t[2] = 0;
                SetRotMatrix(&m);
                SetTransMatrix(&m);
                RotTransSV(&pos, &s->v, &flag);
                s->scale = rand() % 0x2000 + 0x6000;
            }
            snd_request.id = 0x28;
            snd_request.arg[0] = battle_pan_of(&D_801518E4[bushin2_attacker].node.pos);
            snd_request.arg[1] = 0x285;
            snd_submit_request();
            snd_request.id = 0x29;
            snd_request.arg[0] = battle_pan_of(&D_801518E4[bushin2_attacker].node.pos);
            snd_request.arg[1] = 0x22A;
            snd_submit_request();
        }
        if (bushin2_blow >= 5) {
            s = TASK(battle_task_start(bushin2_flash_task));
            battle_bone_position(bushin2_target, D_801518E4[bushin2_target].bone[0], &s->pos);
            s->scale = 0x3000;
            s->x1A = 0;
        }
        bushin2_blow++;
    }
    if (t->frame == 0x109) {
        D_800F5B74 = 0;
        D_800F8380 &= ~7;
    }
    if (++t->frame == 0x118) {
        bushin2_done = 1;
        D_800FAFDC = 0;
        t->state = -1;
    }
}
#else
INCLUDE_ASM("asm/magic/bushin2/nonmatchings/bushin2", bushin2_director_task);
#endif

/* Runs the streaks; ends with the director. */
void bushin2_streaks_task(void)
{
    Bushin2Task *t = TASK(D_8015169C);
    Bushin2Task *p = bushin2_streaks;

    for (bushin2_streak = 0; bushin2_streak < 200; bushin2_streak++, p++) {
        if (p->state == 1) {
            bushin2_streak_task();
            if (p->state == -1)
                p->state = p->frame = 0;
        }
    }
    if (bushin2_done == 1)
        t->state = -1;
}

void bushin2_streaks_start(void)
{
    Bushin2Task *p = bushin2_streaks;
    short i;

    for (i = 0; i < 200; i++) {
        p->state = p->frame = 0;
        p++;
    }
    battle_task_start(bushin2_streaks_task);
}

/* A free streak, now taken. With all 200 taken it plays sound 6 and returns what that left: never seen to happen. */
short bushin2_new_streak(void)
{
    Bushin2Task *p = bushin2_streaks;
    short i;

    for (i = 0; i < 200; i++, p++) {
        if (!p->state) {
            p->state = 1;
            return i;
        }
    }
    battle_play_effect_at_actor(6, -1, 0x40);
}

void bushin2_begin(int targets, int attacker)
{
    Bushin2Task *t;
    SVECTOR unused;
    short d;
    int z;

    battle_task_start(bushin2_flip_task);
    battle_queue_tim(bushin2_tim, 0, 0, 0);
    bushin2_targets = targets;
    bushin2_attacker = attacker;
    battle_targets_middle(targets, &bushin2_targets_middle);
    t = TASK(battle_task_start(bushin2_director_task));
    t->pos.vx = POS(attacker)->vx;
    t->pos.vy = POS(attacker)->vy;
    t->pos.vz = POS(attacker)->vz;
    t->v.vx = POS(D_801517F0[0])->vx;
    t->v.vy = POS(D_801517F0[0])->vy;
    t->v.vz = POS(D_801517F0[0])->vz;
    /* a step a quarter of the way to beside the first target */
    d = D_801518E4[D_801517F0[0]].size + 1500;
    z = t->v.vz;
    z = z < t->pos.vz ? z + d : z - d;
    t->v.vz = z;
    t->v.vx = (t->v.vx - t->pos.vx) / 4;
    t->v.vz = (t->v.vz - t->pos.vz) / 4;
    D_800F5B71 = 0;
    D_800F5B72 = 0;
    D_800F5B70 = 0x60;
    battle_ease_start(0x1000, 10);
    D_800FAFDC = 1;
    bushin2_streaks_start();
}
