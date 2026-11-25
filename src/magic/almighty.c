/* MAGIC/ALMIGHTY.BIN: 0x801B0000-0x801B0574, then its sprite and tables. On each target (10 frames apart), for 10
 * frames, a ring of sparks (6 on one target, else 3) flies out from the target's hit bone, each a sprite that slows,
 * tilts down and runs through 17 frames of animation; sound 0x8B per target. GCC 2.6.3, ASPSX 2.21, -G0, its one
 * divide checked (--expand-div). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* A target's task: for 10 frames it throws a ring of sparks from the hit bone, then queues the hit. */
typedef struct {
    short state, frame, target;
    short pad6;
    SVECTOR pos;
} AlmightyTarget;

/* A spark: flies along its turn at speed / 16 a frame, slowing by an eighth, its tilt easing to -0x400. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
    SVECTOR rot;
    short speed;
    short scale;
    short spin; /* added to rot.vx each frame */
} AlmightySpark;

typedef struct {
    SVECTOR v;
    MATRIX m;
} AlmightyScratch;
#define SCRATCH ((AlmightyScratch *)0x1F800000)

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
int battle_count_targets(int mask);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

extern BattleSprite almighty_sprite;
extern unsigned char almighty_spark_u[]; /* the spark's frames' u */
extern SVECTOR almighty_turn;         /* the next spark's turn */
extern int almighty_sparks;             /* sparks per ring */
extern unsigned char almighty_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *almighty_packet;       /* the next free packet */
extern short D_800F836C;

void almighty_begin(int targets, int arg);

void almighty_start(int targets, int arg)
{
    almighty_begin(targets, arg);
}

void almighty_spark_task(void)
{
    AlmightySpark *s = (AlmightySpark *)&D_80162978[D_8015169C];
    AlmightyScratch *sc;

    almighty_sprite.u = almighty_spark_u[s->frame];
    battle_place_scaled(&s->pos, s->scale, 0);
    almighty_packet = battle_draw_sprite(&almighty_sprite, D_801517C0->ot, 12, almighty_packet);
    sc = SCRATCH;
    if (D_80062D98)
        return;
    if (++s->frame > 16) {
        s->state = -1;
        return;
    }
    sc->v.vx = s->speed;
    sc->v.vy = 0;
    sc->v.vz = 0;
    RotMatrixYXZ(&s->rot, &sc->m);
    ApplyMatrixSV(&sc->m, &sc->v, &sc->v);
    s->pos.vx += sc->v.vx >> 4;
    s->pos.vy += sc->v.vy >> 4;
    s->pos.vz += sc->v.vz >> 4;
    s->speed -= s->speed >> 3;
    s->rot.vz += (-0x400 - s->rot.vz) >> 2;
    s->rot.vx += s->spin;
}

void almighty_target_task(void)
{
    AlmightyTarget *t = (AlmightyTarget *)&D_80162978[D_8015169C];
    AlmightySpark *s;
    int i;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        almighty_turn.vy = rand() & 0xFFF;
        for (i = 0; i < almighty_sparks; i++) {
            s = (AlmightySpark *)&D_80162978[battle_task_start(almighty_spark_task)];
            s->pos = t->pos;
            s->scale = rand() % 0x2000 + 0x1000;
            s->rot = almighty_turn;
            s->speed = (rand() % 400 + 100) * 16;
            s->spin = rand() % 100 - 50;
            almighty_turn.vy += 0x1000 / almighty_sparks;
        }
    } else {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void almighty_target(int target, int arg)
{
    AlmightyTarget *t = (AlmightyTarget *)&D_80162978[battle_task_start(almighty_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->pos.vy = 0;
    battle_sound(0x20, battle_pan_of(&t->pos), 0x8B);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void almighty_flip_task(void)
{
    AlmightyTarget *t = (AlmightyTarget *)&D_80162978[D_8015169C];

    almighty_packet = (POLY_FT4 *)almighty_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void almighty_begin(int targets, int arg)
{
    int n;

    battle_task_start(almighty_flip_task);
    n = battle_count_targets(targets);
    almighty_sparks = n == 1 ? 6 : 3;
    battle_each_target(targets, arg, n > 3 ? 10 : 0, almighty_target);
    D_800F836C = 0;
}
