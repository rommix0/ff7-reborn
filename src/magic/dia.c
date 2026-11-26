/* MAGIC/DIA.BIN: 0x801B0000-0x801B243C, then its texture, models, flipbooks and draw records, and past the file its
 * packet buffers. A light gathers at the attacker's bone 9 (motes drawn in, rays swept round it, rings), sparks
 * shoot from it at the targets' middle and drops and splashes rain round them, then a beam and a burst go out along
 * the line to the targets with a flash; the targets are hit at frame 80. Sounds 0x2A8, 0x12E, 0x176.
 * Needs MASPSXFLAGS=--expand-div (its divides carry break checks).
 * The (unsigned) casts before >> into a short: the game's shifts are logical there; the short keeps the same bits. */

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
    SVECTOR vel; /* a ray's turn */
    short angle;
    short kind; /* a flipbook or model set */
    short fade;
    short spin; /* a ray's length */
    short pad1C;
    short attacker;
} DiaTask;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, short scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int battle_pan_of(SVECTOR *v);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern short D_801590D4; /* the battle task running */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */

extern unsigned char dia_tim[]; /* the texture */
extern unsigned char dia_burst_model0[], dia_burst_model1[], dia_burst_model2[]; /* the burst's models */
extern unsigned char dia_beam_model0[], dia_beam_model1[]; /* the beam's models */
extern int dia_drop_frames; /* dia_drop's frames */
extern short dia_beam_out; /* set once the beam is out: the splashes are drawn in to its foot */
extern BattleDraw dia_ring_draw; /* a ring */
extern SVECTOR dia_ring_rot;
extern BattleDraw dia_glow_draw; /* the glow at the bone */
extern BattleDraw dia_mote_draw; /* a mote */
extern SVECTOR dia_mote_rot;
extern VECTOR dia_ray_scale;
extern BattleDraw dia_ray_draw; /* a ray */
extern SVECTOR dia_ray_rot;
extern BattleSpriteSet dia_splash; /* a splash */
extern int *dia_splash_flipbooks[2]; /* its flipbooks: the frame count at +4 */
extern VECTOR dia_spark_scale;
extern BattleDraw dia_spark_draw; /* a spark */
extern void *dia_spark_models[6]; /* its models, 3 a kind */
extern BattleSpriteSet dia_drop; /* a drop (a battle task) */
extern SVECTOR dia_trail_rot;
extern BattleDraw dia_trail_draw; /* the burst's trail */
extern SVECTOR dia_beam_rot;
extern BattleDraw dia_beam_draw; /* the beam */
extern VECTOR dia_burst_scale;
extern BattleDraw dia_burst_draw; /* the burst */
extern BattleSpriteSet dia_burst_glow; /* the burst's glow */
extern SVECTOR dia_burst_rot;
extern SVECTOR dia_ray_end; /* a ray's end */
extern SVECTOR dia_pull; /* a splash to the beam's foot */
extern int dia_pull_length; /* its pull */
extern unsigned char dia_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *dia_packet; /* the next free packet */
extern short dia_targets; /* the targets */
extern short dia_attacker; /* the attacker */
extern SVECTOR dia_hand; /* the attacker's bone 9 (its hand?) */
extern SVECTOR dia_beam_foot; /* the beam's foot */
extern MATRIX dia_aim; /* turned toward the targets */

void dia_begin(int targets, int attacker);
void dia_main_task(void);

void dia_start(int targets, int attacker)
{
    dia_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void dia_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random; nothing here calls it. */
void dia_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye. */
void dia_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dia_flip_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    dia_packet = dia_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A ring at the bone, swelling and fading, 20 frames. */
void dia_ring_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    dia_set_gte(&t->pos, &dia_ring_rot, rsin(t->frame * 51) * 6, -1000);
    SetFarColor(0, 0, 0);
    dia_ring_draw.shade = rsin(t->frame * 51);
    dia_packet = battle_draw_part(&dia_ring_draw, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The glow at the bone, 80 frames. */
void dia_glow_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, rsin(t->frame * 12) * 6, -1000);
    SetFarColor(0, 0, 0);
    dia_glow_draw.shade = 0x1000 - (rsin(t->frame * 25) * 0x1000 >> 12);
    dia_packet = battle_draw_part(&dia_glow_draw, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 80)
        t->state = -1;
}

/* A mote drawn in to the bone, 15 frames. */
void dia_mote_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    dia_set_gte(&t->pos, &dia_mote_rot, rsin(t->frame * 68) >> 1, -1000);
    SetFarColor(0, 0, 0);
    dia_packet = battle_draw_part(&dia_mote_draw, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 15)
        t->state = -1;
}

/* A ray from the bone, turned by vel, its end drawn in, 15 frames. */
void dia_ray_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    MATRIX m, turn, out;

    RotMatrixZYX(&t->vel, &turn);
    dia_ray_end.vx = 0;
    dia_ray_end.vy = 0;
    dia_ray_end.vz = t->spin;
    ApplyMatrixSV(&turn, &dia_ray_end, &dia_ray_end);
    dia_ray_end.vx += dia_hand.vx;
    dia_ray_end.vy += dia_hand.vy;
    dia_ray_end.vz += dia_hand.vz;
    RotMatrix(&dia_ray_rot, &m);
    MulMatrix0(&turn, &m, &m);
    ScaleMatrix(&m, &dia_ray_scale);
    m.t[0] = dia_ray_end.vx;
    m.t[1] = dia_ray_end.vy;
    m.t[2] = dia_ray_end.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    dia_ray_draw.shade = rcos(t->frame * 68);
    dia_packet = battle_draw_part(&dia_ray_draw, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    t->spin -= 533;
    if (++t->frame == 15)
        t->state = -1;
}

/* A splash round the targets, slowing; once the beam is out it is drawn in to the beam's foot and fades. */
void dia_splash_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x4000, 0);
    dia_splash.data = (unsigned char *)dia_splash_flipbooks[t->kind];
    dia_splash.frame = t->frame >> 1;
    dia_splash.r = dia_splash.g = dia_splash.b = t->fade * 10;
    dia_packet = battle_draw_sprite_set(&dia_splash, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    t->vel.vx -= t->vel.vx / 8;
    t->vel.vy -= t->vel.vy / 8;
    t->vel.vz -= t->vel.vz / 8;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (dia_beam_out) {
        if (!--t->fade) {
            t->state = -1;
            return;
        }
        dia_pull.vx = t->pos.vx - dia_beam_foot.vx;
        dia_pull.vy = t->pos.vy - dia_beam_foot.vy;
        dia_pull.vz = 0;
        dia_pull_length = SquareRoot0(dia_pull.vx * dia_pull.vx + dia_pull.vy * dia_pull.vy);
        if (!dia_pull_length) {
            t->state = -1;
            return;
        }
        if (dia_pull_length < 2000) {
            dia_pull_length = (2000 - dia_pull_length) / 5;
            VectorNormalSS(&dia_pull, &dia_pull);
            t->pos.vx += dia_pull.vx * dia_pull_length >> 12;
            t->pos.vy += dia_pull.vy * dia_pull_length >> 12;
        }
    }
    if (++t->frame >= dia_splash_flipbooks[t->kind][1] * 2)
        t->state = -1;
}

/* A spark shot from the bone toward the targets, pulsing, 8 frames or till it drops below the floor. */
void dia_spark_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    MATRIX m, out;
    short i;

    battle_look_matrix(&t->vel, &m);
    dia_spark_scale.vz = (rsin(t->frame << 7) * 0x1000 >> 12) + 0x1000;
    ScaleMatrix(&m, &dia_spark_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    for (i = 0; i < 3; i++) {
        dia_spark_draw.model = dia_spark_models[t->kind * 3 + i];
        dia_packet = battle_draw_part(&dia_spark_draw, D_801517C0->ot, 12, dia_packet);
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 8 || t->pos.vy > 0)
        t->state = -1;
}

/* A drop thrown up round the targets, slowing (a battle task). */
void dia_drop_task(void)
{
    DiaTask *t = (DiaTask *)&D_801621F0[D_801590D4];
    unsigned short frame;

    battle_place_scaled(&t->pos, 0x2800, 0);
    dia_drop.frame = frame = t->frame;
    if (t->kind) {
        dia_drop.frame = frame | 0x8000;
        dia_drop.clut = 0x40;
    }
    D_80163C74 = battle_draw_sprite_set(&dia_drop, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->vel.vx -= t->vel.vx / 8;
    t->vel.vy -= t->vel.vy / 8;
    t->vel.vz -= t->vel.vz / 8;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= dia_drop_frames)
        t->state = -1;
}

/* The burst's trail left on its path, shrinking, from frame 3 to 20. */
void dia_trail_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    MATRIX m, out;
    VECTOR scale;

    if (t->frame >= 3) {
        RotMatrixYXZ(&dia_trail_rot, &m);
        MulMatrix0(&dia_aim, &m, &m);
        scale.vx = scale.vy = scale.vz = 0x6000 - t->frame * 600;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &out);
        SetRotMatrix(&out);
        SetTransMatrix(&out);
        SetFarColor(0, 0, 0);
        dia_trail_draw.shade = rsin(t->frame * 51);
        dia_packet = battle_draw_part(&dia_trail_draw, D_801517C0->ot, 12, dia_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The beam toward the targets: narrowing, stretching out over 6 frames, 20 frames. */
void dia_beam_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    MATRIX m, out;
    VECTOR scale;
    int n;

    RotMatrixYXZ(&dia_beam_rot, &m);
    MulMatrix0(&dia_aim, &m, &m);
    scale.vx = scale.vz = 0x6000 - t->frame * 450;
    n = t->frame;
    if (n > 6)
        n = 6;
    scale.vy = n * 1800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    dia_beam_draw.shade = (unsigned)rsin(t->frame * 51) >> 1;
    dia_beam_draw.model = dia_beam_model0;
    dia_packet = battle_draw_part(&dia_beam_draw, D_801517C0->ot, 12, dia_packet);
    dia_beam_draw.model = dia_beam_model1;
    dia_packet = battle_draw_part(&dia_beam_draw, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The burst flying out toward the targets with its glow, leaving a trail each frame, 6 frames. */
void dia_burst_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    DiaTask *p;
    MATRIX m, out;
    SVECTOR unused;

    RotMatrixYXZ(&dia_burst_rot, &m);
    MulMatrix0(&dia_aim, &m, &m);
    ScaleMatrix(&m, &dia_burst_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    dia_burst_draw.shade = (unsigned)rcos(t->frame * 51) >> 5;
    dia_burst_draw.model = dia_burst_model0;
    dia_packet = battle_draw_part(&dia_burst_draw, D_801517C0->ot, 12, dia_packet);
    dia_burst_draw.model = dia_burst_model1;
    dia_packet = battle_draw_part(&dia_burst_draw, D_801517C0->ot, 12, dia_packet);
    dia_burst_draw.model = dia_burst_model2;
    dia_packet = battle_draw_part(&dia_burst_draw, D_801517C0->ot, 12, dia_packet);
    battle_place_scaled(&t->pos, 0x4000, 0);
    dia_burst_glow.r = dia_burst_glow.g = dia_burst_glow.b = (unsigned)rsin(t->frame * 51) >> 5;
    dia_burst_glow.frame = t->frame % 2;
    dia_packet = battle_draw_sprite_set(&dia_burst_glow, D_801517C0->ot, 12, dia_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    p = (DiaTask *)&D_80162978[battle_task_start(dia_trail_task)];
    p->pos.vx = t->pos.vx;
    p->pos.vy = t->pos.vy;
    p->pos.vz = t->pos.vz;
    if (++t->frame == 6)
        t->state = -1;
}

/* The white flash, up and down over 30 frames. */
void dia_flash_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    int level;

    level = rsin(t->frame * 68) * 0xFF0 >> 16;
    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(level, level, level);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* The effect's clock, 90 frames: starts every other task on its frames, the sounds, and the hits at 80. */
void dia_main_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    DiaTask *p;
    SVECTOR v, r;
    MATRIX m;
    short i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (DiaTask *)&D_80162978[battle_task_start(dia_glow_task)];
        p->pos.vx = dia_hand.vx;
        p->pos.vy = dia_hand.vy;
        p->pos.vz = dia_hand.vz;
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(&D_801518E4[dia_attacker].node.pos);
        snd_request.arg[1] = 0x2A8;
        snd_submit_request();
    }
    if (t->frame >= 0 && t->frame < 20) {
        p = (DiaTask *)&D_80162978[battle_task_start(dia_mote_task)];
        p->pos.vx = dia_hand.vx;
        p->pos.vy = dia_hand.vy;
        p->pos.vz = dia_hand.vz;
        v.vx = 0;
        v.vy = 0;
        v.vz = 4000;
        r.vx = rand() % 1600 - 800;
        r.vy = rand() % 1600 - 800;
        r.vz = 0;
        RotMatrix(&r, &m);
        ApplyMatrixSV(&m, &v, &v);
        p->pos.vx += v.vx;
        p->pos.vy += v.vy;
        p->pos.vz += v.vz;
        p->vel.vx = -v.vx / 15;
        p->vel.vy = -v.vy / 15;
        p->vel.vz = -v.vz / 15;
    }
    if (t->frame >= 10 && t->frame < 25) {
        for (i = 0; i < 4; i++) {
            p = (DiaTask *)&D_80162978[battle_task_start(dia_ray_task)];
            p->vel.vx = rand() % 1600 - 800;
            p->vel.vy = 0;
            p->vel.vz = rand() % 4096;
            p->spin = 8000;
        }
    }
    if (t->frame >= 60 && t->frame < 75 && !(t->frame % 5)) {
        p = (DiaTask *)&D_80162978[battle_task_start(dia_ring_task)];
        p->pos.vx = dia_hand.vx;
        p->pos.vy = dia_hand.vy;
        p->pos.vz = dia_hand.vz;
    }
    if (t->frame == 30) {
        snd_request.id = 0x29;
        snd_request.arg[0] = battle_pan_of(&D_801518E4[dia_attacker].node.pos);
        snd_request.arg[1] = 0x12E;
        snd_submit_request();
    }
    if (t->frame >= 30 && t->frame < 60) {
        for (i = 0; i < 4; i++) {
            p = (DiaTask *)&D_80162978[battle_task_start(dia_spark_task)];
            a = rand() % 4096;
            p->pos.vx = dia_hand.vx + (rcos(a) * 600 >> 12);
            p->pos.vy = dia_hand.vy + (rsin(a) * 600 >> 12);
            p->pos.vz = dia_hand.vz;
            v.vx = t->pos.vx + (rcos(a) * 2000 >> 12);
            v.vy = 0;
            v.vz = t->pos.vz - (rsin(a) * 2000 >> 12);
            v.vx -= p->pos.vx;
            v.vy -= p->pos.vy;
            v.vz -= p->pos.vz;
            VectorNormalSS(&v, &v);
            p->vel.vx = v.vx * 125 >> 9;
            p->vel.vy = v.vy * 125 >> 9;
            p->vel.vz = v.vz * 125 >> 9;
            p->kind = rand() % 2;
            p->angle = a;
        }
    }
    if (t->frame >= 35 && t->frame < 50) {
        for (i = 0; i < 3; i++) {
            p = (DiaTask *)&D_801621F0[battle_task60_start(dia_drop_task)];
            rand();
            v.vx = 0;
            v.vy = -rand() % 1200;
            v.vz = 0;
            r.vx = rand() % 2048 - 1024;
            r.vy = rand() % 4096;
            r.vz = 0;
            RotMatrixYXZ(&r, &m);
            ApplyMatrixSV(&m, &v, &v);
            p->pos.vx = t->pos.vx + v.vx;
            p->pos.vy = t->pos.vy + v.vy;
            p->pos.vz = t->pos.vz + v.vz;
            p->vel.vx = v.vx / 4;
            p->vel.vy = v.vy / 4;
            p->vel.vz = v.vz / 4;
            p->kind = rand() % 2;
        }
    }
    if (t->frame >= 40 && t->frame < 55) {
        for (i = 0; i < 3; i++) {
            p = (DiaTask *)&D_80162978[battle_task_start(dia_splash_task)];
            rand();
            v.vx = 0;
            v.vy = -rand() % 1500;
            v.vz = 0;
            r.vx = rand() % 2048 - 1024;
            r.vy = rand() % 4096;
            r.vz = 0;
            RotMatrixYXZ(&r, &m);
            ApplyMatrixSV(&m, &v, &v);
            p->pos.vx = t->pos.vx + v.vx;
            p->pos.vy = t->pos.vy + v.vy;
            p->pos.vz = t->pos.vz + v.vz;
            p->vel.vx = v.vx / 4;
            p->vel.vy = v.vy / 4;
            p->vel.vz = v.vz / 4;
            p->kind = rand() % 2;
            p->fade = 12;
        }
    }
    if (t->frame == 60) {
        p = (DiaTask *)&D_80162978[battle_task_start(dia_beam_task)];
        p->pos.vx = dia_hand.vx;
        p->pos.vy = dia_hand.vy;
        p->pos.vz = dia_hand.vz;
        p = (DiaTask *)&D_80162978[battle_task_start(dia_burst_task)];
        p->pos.vx = dia_hand.vx;
        p->pos.vy = dia_hand.vy;
        p->pos.vz = dia_hand.vz;
        v.vx = 0;
        v.vy = 0;
        v.vz = 1200;
        ApplyMatrixSV(&dia_aim, &v, &p->vel);
    }
    if (t->frame == 60) {
        dia_beam_foot.vx = t->pos.vx;
        dia_beam_foot.vy = -1000;
        dia_beam_foot.vz = t->pos.vz;
        dia_beam_out = 1;
    }
    if (t->frame == 70) {
        battle_task_start(dia_flash_task);
        snd_request.id = 0x28;
        snd_request.arg[0] = battle_pan_of(&D_801518E4[dia_attacker].node.pos);
        snd_request.arg[1] = 0x176;
        snd_submit_request();
    }
    if (t->frame == 80) {
        snd_request.id = 0x29;
        snd_request.arg[0] = 0;
        snd_request.arg[1] = 0;
        snd_submit_request();
        for (i = 0; i < 10; i++)
            if (dia_targets >> i & 1)
                battle_queue_target_hit(i);
    }
    if (++t->frame == 90) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void dia_begin(int targets, int attacker)
{
    DiaTask *t;
    SVECTOR d;

    battle_task_start(dia_flip_task);
    battle_queue_tim(dia_tim, 0, 0, 0);
    dia_attacker = attacker;
    dia_targets = targets;
    t = (DiaTask *)&D_80162978[battle_task_start(dia_main_task)];
    t->attacker = attacker;
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &dia_hand);
    battle_targets_middle(targets, &t->pos);
    d.vx = t->pos.vx - dia_hand.vx;
    d.vy = t->pos.vy - (short)(dia_hand.vy + 800);
    d.vz = t->pos.vz - dia_hand.vz;
    battle_look_matrix(&d, &dia_aim);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0xE00, 20);
}
