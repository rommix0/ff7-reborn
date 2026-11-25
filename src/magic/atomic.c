/* MAGIC/ATOMIC.BIN: an orb gathers in front of the attacker, falls, flashes and fires at the target, which is hit in a
 * shower of sparks while the stage fades to black and back. Sound 0xCF at the attacker, 0xFA at the target. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);

void battle_queue_tim(void *tim, short page, short x, short y);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);

/* The effect's own: from the attacker's hit bone (from) to the target's (to). */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} AtomicMain;

/* The other tasks: a sprite or a model at pos. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot; /* the orb: rot.vy its fall */
    short angle;
    short kind; /* which sprite; the orb's: its fade */
    short size;
} AtomicPart;

extern unsigned char atomic_tim[]; /* the TIM */
extern unsigned char atomic_core_model[], atomic_flash_model0[], atomic_flash_model1[], atomic_flash_model2[], atomic_shell_model0[], atomic_shell_model1[]; /* models */
extern BattleSpriteSet atomic_spark_set; /* the target's sparks */
extern unsigned char *atomic_spark_kinds[5]; /* their kinds */
extern BattleSpriteSet atomic_beam_set; /* the beam */
extern short atomic_beam_frames[48]; /* its frames */
extern BattleSpriteSet atomic_ring_set; /* the ring's sparks */
extern BattleSpriteSet atomic_glow_set; /* the glow */
extern unsigned char *atomic_glow_kinds[2];
extern BattleDraw atomic_flash_draw; /* the flash */
extern BattleSpriteSet atomic_flash_set;
extern BattleSpriteSet atomic_puff_set; /* the puffs */
extern unsigned char *atomic_puff_kinds[2];
extern short atomic_puff_frames[];
extern BattleDraw atomic_wave_draw; /* the shock wave */
extern short atomic_orb_fade; /* the orb's fade, 0-8 */
extern short atomic_orb_swirl; /* the orb's swirl, 1-32 */
extern VECTOR atomic_orb_scale, atomic_core_scale;
extern BattleDraw atomic_swirl_draw, atomic_shell_draw;
extern unsigned char *atomic_swirl_models[];
extern short atomic_swirl_frames[];
extern short atomic_dome_fade; /* the dome's fade */
extern BattleDraw atomic_dome_draw; /* the dome */
extern volatile int atomic_flash_fade;
extern VECTOR atomic_flash_scale, atomic_wave_scale, atomic_dome_scale;
extern MATRIX atomic_beam_matrix; /* the beam's: at the orb, looking at the target */
extern AtomicPart *atomic_orb; /* the orb */
extern unsigned char atomic_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *atomic_packet; /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void atomic_flip_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];

    atomic_packet = (POLY_FT4 *)atomic_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Puts pos under the camera, turned by rot and scaled: nothing calls it. */
void atomic_place_unused(SVECTOR *pos, SVECTOR *rot, short scale)
{
    MATRIX m, s;
    VECTOR unused;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        s.m[0][i] = s.m[1][i] = s.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)s.t, &flag);
    s.m[0][0] = s.m[1][1] = s.m[2][2] = scale;
    RotMatrixYXZ(rot, &m);
    MulMatrix(&s, &m);
    SetRotMatrix(&s);
    SetTransMatrix(&s);
}

/* A spark at the target: one run of its kind's frames. */
void atomic_spark_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->kind == 4 ? 0x4000 : 0x2000, 0);
    atomic_spark_set.frame = t->frame;
    atomic_spark_set.data = atomic_spark_kinds[t->kind];
    atomic_packet = battle_draw_sprite_set(&atomic_spark_set, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)atomic_spark_kinds[t->kind])[1])
        t->state = -1;
}

/* The beam from the orb to the target, 48 frames. */
void atomic_beam_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];
    VECTOR scale, unused;
    MATRIX m, unused2, w;

    RotMatrix(&t->rot, &m);
    MulMatrix0(&atomic_beam_matrix, &m, &m);
    scale.vy = t->size;
    scale.vx = scale.vz = 0x2000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    atomic_beam_set.frame = atomic_beam_frames[t->frame];
    D_80163C74 = battle_draw_sprite_set(&atomic_beam_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == 48)
        t->state = -1;
}

void atomic_ring_spark_task(void);

/* A spark circling the target, 30 frames, fading from the 22nd. */
#ifdef NON_MATCHING
/* One instruction: the game copies the loaded frame to another register for 30 - frame, this C reloads it as a byte
 (a dozen ways of writing the fade and its type tried). */
void atomic_ring_spark_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];
    SVECTOR p;
    VECTOR unused;
    MATRIX m;
    long flag;
    unsigned char grey;

    grey = 8;
    if (t->frame >= 22)
        grey = 30 - t->frame;
    p.vx = (unsigned)(rcos(t->angle) * 25) >> 7;
    p.vz = (unsigned)(rsin(t->angle) * 25) >> 7;
    p.vy = 0;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&p, &p, &flag);
    {
        SVECTOR unused2; /* the game's frame has 8 bytes past flag */
    }
    battle_place_scaled(&p, t->size, 0);
    ((unsigned char *)&atomic_ring_set.rgbc)[0] = ((unsigned char *)&atomic_ring_set.rgbc)[1] =
        ((unsigned char *)&atomic_ring_set.rgbc)[2] = grey << 4;
    atomic_packet = battle_draw_sprite_set(&atomic_ring_set, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    t->angle += 0x100;
    if (++t->frame == 30)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/atomic/nonmatchings/atomic", atomic_ring_spark_task);
#endif

/* The glow at the orb or the target, flickering, 48 frames. */
void atomic_glow_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];
    battle_place_scaled(&t->pos, (short)((short)(t->frame % 2) * 1024 + (!t->kind ? 0x1000 : 0x2000)), -800);
    atomic_glow_set.data = atomic_glow_kinds[t->kind];
    atomic_packet = battle_draw_sprite_set(&atomic_glow_set, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 48)
        t->state = -1;
}

/* A flash: three models growing and turning, then a flickering sprite, 28 frames. */
void atomic_flash_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    atomic_flash_fade = t->frame < 20 ? 8 : 28 - t->frame;
    rot.vx = rot.vz = 0;
    rot.vy = t->frame << 6;
    RotMatrixYXZ(&rot, &m);
    atomic_flash_scale.vx = atomic_flash_scale.vy = atomic_flash_scale.vz = t->frame * 400;
    ScaleMatrix(&m, &atomic_flash_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    atomic_flash_draw.flags = 8;
    atomic_flash_draw.model = atomic_flash_model0;
    atomic_flash_draw.shade = atomic_flash_fade << 4;
    atomic_packet = battle_draw_part(&atomic_flash_draw, D_801517C0->ot, 12, atomic_packet);
    atomic_flash_draw.model = atomic_flash_model1;
    atomic_packet = battle_draw_part(&atomic_flash_draw, D_801517C0->ot, 12, atomic_packet);
    atomic_flash_draw.flags = 0x88;
    atomic_flash_draw.model = atomic_flash_model2;
    atomic_flash_draw.shade = 0x1000 - (atomic_flash_fade << 9);
    atomic_packet = battle_draw_part(&atomic_flash_draw, D_801517C0->ot, 12, atomic_packet);
    battle_place_scaled(&t->pos, (short)((short)(t->frame % 2) * 1024 + 0x1000), 0);
    atomic_packet = battle_draw_sprite_set(&atomic_flash_set, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 28)
        t->state = -1;
}

/* A puff of one of two kinds, 28 frames. */
void atomic_puff_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    atomic_puff_set.frame = atomic_puff_frames[t->frame];
    atomic_puff_set.data = atomic_puff_kinds[t->kind];
    atomic_packet = battle_draw_sprite_set(&atomic_puff_set, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 28)
        t->state = -1;
}

/* A shock wave round the attacker, widening and flattening as it fades, 20 frames. */
void atomic_wave_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];
    MATRIX w, m;
    SVECTOR rot;

    rot.vx = rot.vz = 0;
    rot.vy = t->frame << 6;
    RotMatrixYXZ(&rot, &m);
    atomic_wave_scale.vx = atomic_wave_scale.vz = t->frame * 250 + 0x800;
    atomic_wave_scale.vy = 0x4000 - t->frame * 800;
    ScaleMatrix(&m, &atomic_wave_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    atomic_wave_draw.shade = 0x80 - t->frame * 4;
    atomic_packet = battle_draw_part(&atomic_wave_draw, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The orb: a swirl, its shell and a turning core, falling until its fall slows to nothing, fading out from frame 73. */
void atomic_orb_task(void)
{
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX w, m;

    rot.vx = rot.vy = rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &atomic_orb_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    atomic_swirl_draw.shade = (8 - atomic_orb_fade) << 4;
    atomic_swirl_draw.model = atomic_swirl_models[atomic_swirl_frames[atomic_orb_swirl]];
    atomic_packet = battle_draw_part(&atomic_swirl_draw, D_801517C0->ot, 12, atomic_packet);
    SetFarColor(0, 0, 0);
    atomic_shell_draw.shade = atomic_orb_fade * 512;
    atomic_shell_draw.model = atomic_shell_model0;
    atomic_packet = battle_draw_part(&atomic_shell_draw, D_801517C0->ot, 12, atomic_packet);
    atomic_shell_draw.model = atomic_shell_model1;
    atomic_packet = battle_draw_part(&atomic_shell_draw, D_801517C0->ot, 12, atomic_packet);
    rot.vx = 0;
    rot.vy = rot.vz = t->frame * 64;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &atomic_core_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    atomic_shell_draw.model = atomic_core_model;
    atomic_packet = battle_draw_part(&atomic_shell_draw, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (t->rot.vy < 0) {
        t->pos.vy += t->rot.vy;
        t->rot.vy += 10;
    }
    if (!t->rot.vy)
        atomic_orb_swirl = atomic_orb_swirl == 32 ? 1 : atomic_orb_swirl + 1;
    if (t->frame >= 73)
        atomic_orb_fade++;
    t->kind = atomic_orb_fade;
    if (++t->frame == 80)
        t->state = -1;
}

/* A dark dome over the battle that grows for 8 frames and fades from frame 93, 100 frames. */
void atomic_dome_task(void)
{
    MATRIX w;
    MATRIX m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
    AtomicPart *t = (AtomicPart *)&D_80162978[D_8015169C];

    atomic_dome_scale.vx = atomic_dome_scale.vy = atomic_dome_scale.vz = t->frame < 8 ? t->frame * 0x600 : 0x3000;
    ScaleMatrix(&m, &atomic_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    atomic_dome_draw.shade = atomic_dome_fade * 512;
    atomic_packet = battle_draw_part(&atomic_dome_draw, D_801517C0->ot, 12, atomic_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 93)
        atomic_dome_fade++;
    if (++t->frame == 100)
        t->state = -1;
}

/* The effect's frames: the dome and fade at 0, the orb at 20, shock waves every 5 frames from 10, puffs and flashes
 * 30-37, the beam and the glows at 30, the circling sparks at 50, sparks on the target 51-79 and 87-93, the hit at 90. */
void atomic_main_task(void)
{
    AtomicMain *t = (AtomicMain *)&D_80162978[D_8015169C];
    AtomicPart *n, *m;
    SVECTOR dist, dir;
    MATRIX unused;
    SVECTOR unused2;
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_dome_task)];
        n->pos.vx = 0;
        n->pos.vy = 0;
        n->pos.vz = 0;
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        battle_ease_start(0x1000, 20);
    }
    if (t->frame == 20) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_orb_task)];
        n->pos.vy = -400;
        atomic_orb = n;
        n->pos.vx = 0;
        n->pos.vz = 0;
        n->rot.vy = -140;
    }
    if (t->frame >= 10 && t->frame < 30 && !(t->frame % 5)) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_wave_task)];
        n->pos.vx = 0;
        n->pos.vy = 0;
        n->pos.vz = 0;
    }
    if (t->frame >= 30 && t->frame < 38) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_puff_task)];
        n->pos.vx = rand() % 4000 - 2000;
        n->pos.vy = 0;
        n->pos.vz = rand() % 4000 - 2000;
        n->kind = rand() % 2;
        m = (AtomicPart *)&D_80162978[battle_task_start(atomic_flash_task)];
        m->pos.vx = n->pos.vx;
        m->pos.vy = 0;
        m->pos.vz = n->pos.vz;
    }
    if (t->frame == 30) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_glow_task)];
        dir.vx = t->to.vx - atomic_orb->pos.vx;
        dir.vy = t->to.vy - atomic_orb->pos.vy;
        dir.vz = t->to.vz - atomic_orb->pos.vz;
        battle_look_matrix(&dir, &atomic_beam_matrix);
        atomic_beam_matrix.t[0] = atomic_orb->pos.vx;
        atomic_beam_matrix.t[1] = atomic_orb->pos.vy;
        atomic_beam_matrix.t[2] = atomic_orb->pos.vz;
        SetRotMatrix(&atomic_beam_matrix);
        SetTransMatrix(&atomic_beam_matrix);
        dir.vx = 0;
        dir.vy = 0;
        dir.vz = 600;
        RotTransSV(&dir, &n->pos, &flag);
        n->kind = 0;
        m = (AtomicPart *)&D_80162978[battle_task_start(atomic_beam_task)];
        dist.vx = t->to.vx - n->pos.vx;
        dist.vy = t->to.vy - n->pos.vy;
        dist.vz = t->to.vz - n->pos.vz;
        i = SquareRoot0(dist.vx * dist.vx + dist.vy * dist.vy + dist.vz * dist.vz);
        m->size = (i << 12) / 900;
        m->pos.vx = n->pos.vx;
        m->pos.vy = n->pos.vy;
        m->pos.vz = n->pos.vz;
        m->rot.vx = 0;
        m->rot.vy = -0x400;
        m->rot.vz = 0x400;
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_glow_task)];
        n->pos.vx = t->to.vx;
        n->pos.vy = t->to.vy;
        n->pos.vz = t->to.vz;
        n->kind = 1;
    }
    if (t->frame == 50) {
        for (i = 0; i < 6; i++) {
            n = (AtomicPart *)&D_80162978[battle_task_start(atomic_ring_spark_task)];
            n->pos.vx = t->to.vx;
            n->pos.vy = t->to.vy;
            n->pos.vz = t->to.vz;
            n->rot.vx = n->rot.vy = 0;
            n->rot.vz = i * 170 - 0x200;
            n->angle = rand() % 4096;
            n->size = (rand() % 4 << 9) + 0x1800;
        }
    }
    if (t->frame >= 51 && t->frame < 80) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_spark_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vx += rand() % 1000 - 500;
        n->pos.vy += rand() % 1000 - 500;
        n->pos.vz += rand() % 1000 - 500;
        n->kind = rand() % 4;
    }
    if (t->frame >= 87 && t->frame < 94) {
        n = (AtomicPart *)&D_80162978[battle_task_start(atomic_spark_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vx += rand() % 1000 - 500;
        n->pos.vy += rand() % 1000 - 500;
        n->pos.vz += rand() % 1000 - 500;
        n->kind = 4;
    }
    if (t->frame == 90) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0xFA, t->target, 0);
        battle_ease_start(0, 20);
    }
    if (++t->frame == 100)
        t->state = -1;
}

void atomic_target(int target, int attacker)
{
    AtomicMain *t = (AtomicMain *)&D_80162978[battle_task_start(atomic_main_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void atomic_start(int targets, int attacker)
{
    battle_task_start(atomic_flip_task);
    battle_queue_tim(atomic_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, atomic_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xCF, attacker, 0);
}
