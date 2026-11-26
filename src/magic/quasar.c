/* MAGIC/QUASAR.BIN: 0x801B0000-0x801B1540, then its texture, models, flipbooks and sprites to 0x801D754C, two 48 KB
 * packet buffers and past the file its state. A glowing orb rises from the attacker's bone 9 for 15 frames as the
 * scene fades; then it bursts: a flash, a spinning core of 11 models with a flicker and a ring, 10 flames in a fan
 * pointed at the targets' middle, sparks and shards thrown along that line, each shard leaving a ripple where it
 * reaches the ground. The targets are hit at frame 70; sound 0x131 at the start. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot; /* a flame's turn; a spark's or a shard's vel */
    short step;   /* a flame's, into its frame table */
    short kind;   /* a flame's frame table and flipbook; a shard's model */
    short scale;  /* a flame's height; the others' size */
} QuasarTask;

void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int SquareRoot0(int a);
int rsin(int a);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_ease_start(int to, int n);
extern struct {
    short v;
} D_800F5B74; /* the scene's fade */

extern unsigned char quasar_texture[]; /* the texture (a TIM) */
extern unsigned char quasar_ring_model[]; /* the core's ring */
extern unsigned char quasar_flicker_model[]; /* the core's flicker */
extern unsigned char quasar_flame_book0[], quasar_flame_book1[]; /* the flames' flipbooks */
extern int quasar_sprite_frames; /* the unused sprite's frames */
extern BattleSpriteSet quasar_sprite; /* a sprite nothing here starts */
extern BattleSpriteSet quasar_flame; /* a flame */
extern VECTOR quasar_flame_scale; /* its scale */
extern unsigned short *quasar_flame_frames[2]; /* the flames' frame tables */
extern BattleSpriteSet quasar_spark; /* a spark */
extern BattleDraw quasar_ripple_draw; /* a ripple */
extern BattleDraw quasar_shard_draw; /* a shard */
extern void *quasar_shard_models[6]; /* the shards' models */
extern short quasar_core_level; /* the core's level */
extern BattleDraw quasar_core_draw; /* the core */
extern void *quasar_core_models[10]; /* the core's models, a frame each */
extern BattleSpriteSet quasar_flash; /* the flash */
extern short quasar_flash_level; /* its level */
extern BattleSpriteSet quasar_orb; /* the orb */
extern short quasar_orb_frame; /* its frame */
extern short quasar_orb_level; /* its level */
extern VECTOR quasar_ripple_scale; /* a ripple's scale */
extern VECTOR quasar_shard_scale; /* a shard's scale */
extern VECTOR quasar_core_scale; /* the core's scale */
extern unsigned char quasar_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *quasar_packet; /* the next free packet */
extern short quasar_targets; /* past the file: the targets */
extern SVECTOR quasar_middle; /* their middle */
extern MATRIX quasar_aim; /* turned from the orb to them */
extern short quasar_distance; /* how far they are */

void quasar_begin(int targets, int attacker);
void quasar_core_task(void);

void quasar_start(int targets, int attacker)
{
    quasar_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void quasar_flip_task(void)
{
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];

    quasar_packet = quasar_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void quasar_sprite_task(void)
{
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    quasar_sprite.frame = t->frame;
    quasar_packet = battle_draw_sprite_set(&quasar_sprite, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    if (++t->frame == quasar_sprite_frames)
        t->state = -1;
}

/* A flame: turned by rot in the aim's frame, stretched to its height, looping the last 4 frames of its table; it
 * fades over its last 8 frames. */
void quasar_flame_task(void)
{
    VECTOR unused0;
    MATRIX m, unused1, w;
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];
    short fade, limit;

    fade = 8;
    if (t->frame >= 47)
        fade = 55 - t->frame;
    RotMatrix(&t->rot, &m);
    MulMatrix0(&quasar_aim, &m, &m);
    quasar_flame_scale.vy = t->scale;
    quasar_flame_scale.vx = quasar_flame_scale.vz = 0x2000;
    ScaleMatrix(&m, &quasar_flame_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    quasar_flame.data = !t->kind ? quasar_flame_book0 : quasar_flame_book1;
    quasar_flame.frame = quasar_flame_frames[t->kind][t->step];
    /* fade << 4 into a byte, as the game shifts it */
    quasar_flame.r = quasar_flame.g = quasar_flame.b = (unsigned)(fade << 16) >> 12;
    D_80163C74 = battle_draw_sprite_set(&quasar_flame, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    limit = !t->kind ? 20 : 12;
    if (++t->step == limit)
        t->step -= 4;
    if (++t->frame == 55)
        t->state = -1;
}

/* A spark: drifts by rot, fading over its last 8 frames. */
void quasar_spark_task(void)
{
    long unused;
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];
    short fade;

    fade = 8;
    if (t->frame >= 7)
        fade = 15 - t->frame;
    battle_place_scaled(&t->pos, t->scale, 0);
    quasar_spark.r = quasar_spark.g = quasar_spark.b = fade << 4;
    quasar_packet = battle_draw_sprite_set(&quasar_spark, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->rot.vx;
    t->pos.vy += t->rot.vy;
    t->pos.vz += t->rot.vz;
    if (++t->frame == 15)
        t->state = -1;
}

/* A ripple on the ground, spreading and fading. */
void quasar_ripple_task(void)
{
    SVECTOR rot;
    MATRIX w, m;
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];

    rot.vx = 0;
    rot.vy = t->frame << 8;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    quasar_ripple_scale.vx = quasar_ripple_scale.vy = quasar_ripple_scale.vz = (t->frame << 8) + 0x1000;
    ScaleMatrix(&m, &quasar_ripple_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    quasar_ripple_draw.shade = 0x80 - t->frame * 6;
    quasar_packet = battle_draw_part(&quasar_ripple_draw, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A shard: tumbles along rot, growing and fading over its last 8 frames; a ripple where it reaches the ground. */
void quasar_shard_task(void)
{
    SVECTOR rot;
    MATRIX w, m;
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];
    QuasarTask *r;
    short fade;

    fade = t->frame >= 12 ? 20 - t->frame : 8;
    rot.vx = 0;
    rot.vy = t->frame << 9;
    rot.vz = t->frame << 8;
    RotMatrixYXZ(&rot, &m);
    quasar_shard_scale.vx = quasar_shard_scale.vy = quasar_shard_scale.vz = t->scale;
    ScaleMatrix(&m, &quasar_shard_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    quasar_shard_draw.model = quasar_shard_models[t->kind];
    quasar_shard_draw.shade = fade << 4;
    quasar_packet = battle_draw_part(&quasar_shard_draw, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->rot.vx;
    t->pos.vy += t->rot.vy;
    t->pos.vz += t->rot.vz;
    t->scale += 0x80;
    if (t->pos.vy >= -99) {
        r = (QuasarTask *)&D_80162978[battle_task_start(quasar_ripple_task)];
        r->pos.vx = t->pos.vx;
        r->pos.vy = 0;
        r->pos.vz = t->pos.vz;
        t->state = -1;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* The core: its models spinning, a flicker and a ring; throws a spark every other frame and a shard every third
 * along the aim, scattered a little. */
#ifdef NON_MATCHING
/* The core's shade: the game stores it at its own address, this C off the flags' (and so swaps s4 and s5). */
void quasar_core_task(void)
{
    SVECTOR rot, v;
    MATRIX w, m;
    long flag;
    BattleTask *tasks = D_80162978;
    QuasarTask *t = (QuasarTask *)&tasks[D_8015169C];
    QuasarTask *s;

    rot.vx = rot.vy = rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    quasar_core_scale.vx = quasar_core_scale.vy = quasar_core_scale.vz = 0x1000;
    ScaleMatrix(&m, &quasar_core_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    quasar_core_draw.flags = 8;
    quasar_core_draw.shade = quasar_core_level << 4;
    quasar_core_draw.model = quasar_core_models[t->frame % 10];
    quasar_packet = battle_draw_part(&quasar_core_draw, D_801517C0->ot, 12, quasar_packet);

    rot.vx = 0;
    rot.vy = t->frame << 9;
    rot.vz = t->frame << 8;
    RotMatrixYXZ(&rot, &m);
    quasar_core_scale.vx = quasar_core_scale.vy = quasar_core_scale.vz = 0x1000;
    ScaleMatrix(&m, &quasar_core_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    quasar_core_draw.model = quasar_flicker_model;
    quasar_core_draw.shade = (rand() % 64 + 64) * quasar_core_level / 8;
    quasar_packet = battle_draw_part(&quasar_core_draw, D_801517C0->ot, 12, quasar_packet);

    rot.vx = 0;
    rot.vy = t->frame << 6;
    rot.vz = t->frame << 6;
    RotMatrixYXZ(&rot, &m);
    quasar_core_scale.vx = quasar_core_scale.vy = quasar_core_scale.vz = 0x1000;
    ScaleMatrix(&m, &quasar_core_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    quasar_core_draw.flags = 0x80;
    quasar_core_draw.model = quasar_ring_model;
    quasar_core_draw.shade = 0x1000 - (quasar_core_level << 9);
    quasar_packet = battle_draw_part(&quasar_core_draw, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        quasar_core_level++;
    if (t->frame > 42)
        quasar_core_level--;
    if (!(t->frame & 1)) {
        s = (QuasarTask *)&tasks[battle_task_start(quasar_spark_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->scale = rand() % 2048 + 2048;
        rot.vx = rand() % 1024 - 512;
        rot.vy = rand() % 1024 - 512;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        MulMatrix(&m, &quasar_aim);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        v.vx = 0;
        v.vy = 0;
        v.vz = quasar_distance / 15;
        RotTransSV(&v, &s->rot, &flag);
    }
    if (t->frame % 3 == 0) {
        s = (QuasarTask *)&D_80162978[battle_task_start(quasar_shard_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->kind = rand() % 6;
        s->scale = 0x800;
        rot.vx = rand() % 512 - 256;
        rot.vy = rand() % 512 - 256;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        MulMatrix(&m, &quasar_aim);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        v.vx = 0;
        v.vy = 0;
        v.vz = quasar_distance / 15;
        RotTransSV(&v, &s->rot, &flag);
    }
    if (++t->frame == 50)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/quasar/nonmatchings/quasar", quasar_core_task);
#endif

/* The flash as the orb bursts: grows and fades over 16 frames. */
void quasar_flash_task(void)
{
    QuasarTask *t = (QuasarTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    quasar_flash.r = quasar_flash.g = quasar_flash.b = quasar_flash_level * 8;
    quasar_packet = battle_draw_sprite_set(&quasar_flash, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    t->scale += 0x800;
    quasar_flash_level--;
    if (++t->frame == 16)
        t->state = -1;
}

/* The orb: pulses as it rises for 15 frames, then bursts into the flash, the core and the fan of flames, and fades. */
void quasar_orb_task(void)
{
    BattleTask *tasks = D_80162978;
    QuasarTask *t = (QuasarTask *)&tasks[D_8015169C];
    QuasarTask *s;
    SVECTOR d;
    short i;

    battle_place_scaled(&t->pos, (short)((rsin(t->frame * 3 << 8) << 11 >> 12) + 0x3000), 0);
    quasar_orb.frame = quasar_orb_frame;
    quasar_orb.r = quasar_orb.g = quasar_orb.b = quasar_orb_level * 8;
    quasar_packet = battle_draw_sprite_set(&quasar_orb, D_801517C0->ot, 12, quasar_packet);
    if (D_80062D98)
        return;
    if (t->frame < 15)
        t->pos.vy -= 100;
    if (t->frame == 15) {
        quasar_orb_frame++;
        s = (QuasarTask *)&tasks[battle_task_start(quasar_flash_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->scale = 0x800;
        s = (QuasarTask *)&tasks[battle_task_start(quasar_core_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        d.vx = quasar_middle.vx - t->pos.vx;
        d.vy = quasar_middle.vy - t->pos.vy;
        d.vz = quasar_middle.vz - t->pos.vz;
        battle_look_matrix(&d, &quasar_aim);
        quasar_distance = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
        for (i = 0; i < 10; i++) {
            s = (QuasarTask *)&D_80162978[battle_task_start(quasar_flame_task)];
            s->pos.vx = t->pos.vx;
            s->pos.vy = t->pos.vy;
            s->pos.vz = t->pos.vz;
            s->scale = (quasar_distance << 12) / 2000;
            s->rot.vx = rand() % 1024 - 512;
            s->rot.vy = rand() % 1024 + 512;
            s->rot.vz = 0x400;
            s->step = rand() % 8;
            s->kind = i % 2;
        }
    }
    if (t->frame >= 16)
        quasar_orb_level--;
    if (++t->frame == 30)
        t->state = -1;
}

void quasar_main_task(void)
{
    MATRIX unused0;
    VECTOR unused1;
    SVECTOR unused2;
    BattleTask *tasks = D_80162978;
    QuasarTask *t = (QuasarTask *)&tasks[D_8015169C];
    QuasarTask *s;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (QuasarTask *)&tasks[battle_task_start(quasar_orb_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        D_800F5B74.v = 0x1000;
    }
    if (t->frame == 13)
        battle_fade_in(2);
    if (t->frame == 15)
        battle_fade_out(15);
    if (t->frame == 70) {
        for (i = 0; i < 10; i++) {
            if (quasar_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 80) {
        battle_ease_start(0, 20);
        t->state = -1;
    }
}

void quasar_begin(int targets, int attacker)
{
    QuasarTask *t;

    battle_task_start(quasar_flip_task);
    battle_queue_tim(quasar_texture, 0, 0, 0);
    quasar_targets = targets;
    t = (QuasarTask *)&D_80162978[battle_task_start(quasar_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &quasar_middle);
    battle_play_effect_at_actor(0x131, attacker, 0);
}
