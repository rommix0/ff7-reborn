/* MAGIC/JAKI.BIN: 0x801B0000-0x801B0C2C, then a counter, its texture, the sections the entry hands back, two sprite
 * sets, a matrix and 150 matrices to 0x801B3740, its packet buffers, then a pool of 150 motes. On each target, at
 * once: 15 frames of bursts, sparks flying in from all round to its hit bone (14 split between the targets each
 * frame), half flat, half turned along their way; the hit at frame 15. Sound 0x241 at the start, the screen flashes
 * at 25 and 30 (sound 0x189). GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A target's task: the target in the state's place (never -1 while it runs); pos its hit bone. */
typedef struct {
    short target, frame;
    SVECTOR pos;
} JakiTarget;

/* A spark of the pool (28 bytes): flies by vel; state picks its sprite. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    MATRIX *mat; /* a turned spark's: its turn */
    short scale;
    short pad1A;
} JakiMote;

int rand(void);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_square_matrix(MATRIX *m);
int battle_count_targets(int mask);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern int jaki_next_matrix; /* the next of the turned sparks' matrices */
extern unsigned char jaki_texture[]; /* the texture (a TIM) */
extern BattleSections jaki_sections; /* what the entry returns */
extern BattleSpriteSet jaki_spark_set; /* a flat spark */
extern BattleSpriteSet jaki_turned_set; /* a turned spark */
extern MATRIX jaki_turn; /* a turned spark's own turn */
extern MATRIX jaki_matrices[150]; /* the turned sparks' matrices */
extern unsigned char jaki_packets[2][0x10000]; /* the packets of this frame and the last */
extern unsigned int *jaki_packet; /* the next free packet */
extern int jaki_sparks; /* flat sparks a frame per target */
extern int jaki_turned_sparks; /* turned sparks a frame per target */
extern int jaki_targets; /* the targets */
extern JakiMote jaki_pool[150]; /* the pool */
extern void (*jaki_pool_fns[150])(JakiMote *m); /* each mote's function, 0 free */

void jaki_begin(int targets, int attacker);

BattleSections *jaki_start(int targets, int attacker)
{
    jaki_begin(targets, attacker);
    return &jaki_sections;
}

void jaki_pool_clear(void)
{
    int i;

    for (i = 0; i < 150; i++)
        jaki_pool_fns[i] = 0;
}

JakiMote *jaki_pool_new(void (*fn)(JakiMote *m))
{
    int i;

    for (i = 0; i < 150; i++) {
        if (!jaki_pool_fns[i]) {
            jaki_pool_fns[i] = fn;
            jaki_pool[i].state = 0;
            jaki_pool[i].frame = 0;
            return &jaki_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void jaki_pool_task(void)
{
    JakiTarget *t = (JakiTarget *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 150; i++) {
        if (!jaki_pool_fns[i])
            continue;
        jaki_pool_fns[i](&jaki_pool[i]);
        if (jaki_pool[i].state == -1)
            jaki_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->target = -1;
}

/* A flat spark: brightens 2 frames, dims 3, gone at 5. */
void jaki_spark(JakiMote *m)
{
    int f = m->frame;

    if (f < 2)
        jaki_spark_set.r = jaki_spark_set.g = jaki_spark_set.b = f << 6;
    else if ((f -= 2) < 3)
        jaki_spark_set.r = jaki_spark_set.g = jaki_spark_set.b = -(f << 7) / 2 - 0x80;
    else {
        m->state = -1;
        return;
    }
    battle_place_scaled(&m->pos, m->scale, 0);
    jaki_spark_set.frame = m->state;
    jaki_packet = battle_draw_sprite_set(&jaki_spark_set, D_801517C0->ot, 12, jaki_packet);
    m->frame++;
    m->pos.vx += m->vel.vx;
    m->pos.vy += m->vel.vy;
    m->pos.vz += m->vel.vz;
}

/* A turned spark: as the flat one, dimming by thirds. */
void jaki_turned_spark(JakiMote *m)
{
    MATRIX *mat = (MATRIX *)0x1F800000; /* the scratchpad */
    VECTOR *scale = (VECTOR *)0x1F800020;
    int f = m->frame;

    if (f < 2)
        jaki_turned_set.r = jaki_turned_set.g = jaki_turned_set.b = f << 6;
    else if ((f -= 2) < 3)
        jaki_turned_set.r = jaki_turned_set.g = jaki_turned_set.b = -(f << 7) / 3 - 0x80;
    else {
        m->state = -1;
        return;
    }
    m->mat->t[0] = m->pos.vx;
    m->mat->t[1] = m->pos.vy;
    m->mat->t[2] = m->pos.vz;
    CompMatrix(&D_800FA63C.m, m->mat, mat);
    battle_square_matrix(mat);
    scale->vx = scale->vy = scale->vz = m->scale;
    ScaleMatrix(mat, scale);
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    jaki_packet = battle_draw_sprite_set(&jaki_turned_set, D_801517C0->ot, 12, jaki_packet);
    m->frame++;
    m->pos.vx += m->vel.vx;
    m->pos.vy += m->vel.vy;
    m->pos.vz += m->vel.vz;
}

/* The burst at a target: each frame for 15, sparks start 2500-5000 out on a random bearing and fly in over 5. */
void jaki_burst_task(void)
{
    JakiTarget *t = (JakiTarget *)&D_80162978[D_8015169C];
    SVECTOR *v = (SVECTOR *)0x1F800000; /* the scratchpad */
    MATRIX *mat = (MATRIX *)0x1F800008;
    JakiMote *m;
    int i;

    for (i = 0; i < jaki_sparks; i++) {
        m = jaki_pool_new(jaki_spark);
        v->vx = 0;
        v->vy = rand() & 0xFFF;
        v->vz = -(rand() & 0x7FF);
        RotMatrixYXZ(v, mat);
        v->vx = rand() % 500 + 500;
        v->vy = 0;
        v->vz = 0;
        ApplyMatrixSV(mat, v, v);
        m->pos.vx = t->pos.vx + v->vx * 5;
        m->pos.vy = t->pos.vy + v->vy * 5;
        m->pos.vz = t->pos.vz + v->vz * 5;
        m->vel.vx = -v->vx;
        m->vel.vy = -v->vy;
        m->vel.vz = -v->vz;
        m->scale = rand() % 4096 + 0x1000;
        m->state = rand() % 3;
    }
    for (i = 0; i < jaki_turned_sparks; i++) {
        m = jaki_pool_new(jaki_turned_spark);
        v->vx = 0;
        v->vy = rand() & 0xFFF;
        v->vz = -(rand() & 0x7FF);
        RotMatrixYXZ(v, mat);
        v->vx = rand() % 500 + 500;
        v->vy = 0;
        v->vz = 0;
        ApplyMatrixSV(mat, v, v);
        m->pos.vx = t->pos.vx + v->vx * 5;
        m->pos.vy = t->pos.vy + v->vy * 5;
        m->pos.vz = t->pos.vz + v->vz * 5;
        m->vel.vx = -v->vx;
        m->vel.vy = -v->vy;
        m->vel.vz = -v->vz;
        m->scale = rand() % 4096 + 0x1000;
        m->state = rand() % 3;
        battle_look_matrix(v, mat);
        MulMatrix0(mat, &jaki_turn, &jaki_matrices[jaki_next_matrix]);
        m->mat = &jaki_matrices[jaki_next_matrix];
        jaki_next_matrix = (jaki_next_matrix + 1) % 150;
    }
    if (++t->frame >= 15)
        t->target = -1;
}

/* A target's: the burst from frame 0, the hit at 15; 36 frames. */
void jaki_target_task(void)
{
    BattleTask *tasks = D_80162978;
    JakiTarget *t = (JakiTarget *)&tasks[D_8015169C];

    if (!t->frame)
        ((JakiTarget *)&tasks[battle_task_start(jaki_burst_task)])->pos = t->pos;
    if (t->frame == 15)
        battle_queue_target_hit(t->target);
    if (t->frame == 35)
        t->target = -1;
    t->frame++;
}

void jaki_target(int target, int attacker)
{
    JakiTarget *t = (JakiTarget *)&D_80162978[battle_task_start(jaki_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* The sounds and the flashes. */
void jaki_sound_task(void)
{
    JakiTarget *t = (JakiTarget *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_sound(0x20, battle_pan_of_targets(jaki_targets), 0x241);
    if (t->frame == 25) {
        battle_fade_in(1);
        battle_sound(0x20, 0x40, 0x189);
    } else if (t->frame == 26)
        battle_fade_out(5);
    else if (t->frame == 30) {
        battle_fade_in(1);
        battle_sound(0x20, 0x40, 0x189);
    } else if (t->frame == 31)
        battle_fade_out(10);
    if (t->frame == 35)
        t->target = -1;
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it and the pool are the last tasks running. */
void jaki_flip_task(void)
{
    JakiTarget *t = (JakiTarget *)&D_80162978[D_8015169C];

    jaki_packet = (unsigned int *)jaki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 3)
        t->target = -1;
}

void jaki_begin(int targets, int attacker)
{
    battle_queue_tim(jaki_texture, 0, 0, 0);
    jaki_targets = targets;
    jaki_sparks = jaki_turned_sparks = 14 / battle_count_targets(targets);
    jaki_pool_clear();
    battle_task_start(jaki_flip_task);
    battle_each_target(targets, attacker, 0, jaki_target);
    battle_task_start(jaki_pool_task);
    battle_task_start(jaki_sound_task);
}
