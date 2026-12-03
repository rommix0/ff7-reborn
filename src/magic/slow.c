/* MAGIC/SLOW.BIN, Slow: 0x801B0000-0x801B0A28, then its texture, its model (a working copy and the original) and the
 * model's two other shapes. The model flies in from beside the camera to the targets' middle over 30 frames while it
 * morphs into its second shape, holds 15 frames as it turns upright, then morphs into its third shape over 15 more,
 * spinning, swelling to 4 times and fading out; the hit at frame 45. Drawn twice, the second copy turned about z by
 * the frame. Sound 0x41. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* The effect's task: where the model is and its step a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz;
} SlowTask;

void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);

extern unsigned char slow_texture[]; /* the texture */
extern int slow_model[]; /* the model as drawn, morphed in place */
extern SVECTOR slow_model_verts[]; /* its vertices */
extern int slow_model_orig[]; /* the model as on the disc */
extern SVECTOR slow_shape2[], slow_shape3[]; /* the second and third shapes' vertices */
extern SVECTOR slow_turn; /* the turn while it morphs the last time */
extern BattleDraw slow_draw, slow_draw_turned; /* the model, upright and turned */
extern SVECTOR slow_steps[274]; /* past the file: each vertex's step a frame while it morphs */
extern short slow_targets; /* the targets */
extern SVECTOR slow_middle; /* the targets' middle */
extern MATRIX slow_place; /* the model's place, facing the way it flies */
extern unsigned char slow_packets[2][0x10000]; /* the packets of this frame and the last */
extern unsigned int *slow_packet; /* the next free packet */

void slow_begin(int targets, int attacker);

void slow_start(int targets, int attacker)
{
    slow_begin(targets, attacker);
}

/* Each vertex's step to morph from to to in n frames. */
void slow_morph_steps(SVECTOR *from, SVECTOR *to, int n)
{
    int i;

    for (i = 0; i < 274; from++, to++, i++) {
        slow_steps[i].vx = (to->vx - from->vx) / n;
        slow_steps[i].vy = (to->vy - from->vy) / n;
        slow_steps[i].vz = (to->vz - from->vz) / n;
    }
}

/* One morph step. */
void slow_morph_step(SVECTOR *v)
{
    int i;

    for (i = 0; i < 274; v++, i++) {
        v->vx += slow_steps[i].vx;
        v->vy += slow_steps[i].vy;
        v->vz += slow_steps[i].vz;
    }
}

void slow_main_task(void)
{
    SlowTask *t = (SlowTask *)&D_80162978[D_8015169C];
    MATRIX m, turn;
    SVECTOR rot;
    VECTOR scale, x, y, z;
    int frame, i, shade, flags;

    frame = t->frame;
    if (frame < 30) {
        if (!D_80062D98) {
            if (!frame)
                slow_morph_steps(slow_model_verts, slow_shape2, 30);
            slow_morph_step(slow_model_verts);
            t->pos.vx += t->vx;
            t->pos.vy += t->vy;
            t->pos.vz += t->vz;
        }
        shade = 0;
        flags = 0;
        scale.vx = scale.vy = scale.vz = 0x1000;
    } else if ((frame -= 30) < 15) {
        shade = 0;
        flags = 0;
        scale.vx = scale.vy = scale.vz = 0x1000;
    } else if ((frame -= 15) < 15) {
        if (!D_80062D98) {
            if (!frame) {
                slow_morph_steps(slow_model_verts, slow_shape3, 15);
                for (i = 0; i < 10; i++) {
                    if (slow_targets >> i & 1)
                        battle_queue_target_hit(i);
                }
                slow_turn.vx = slow_turn.vy = slow_turn.vz = 0;
            }
            slow_morph_step(slow_model_verts);
            slow_turn.vx += 0x104;
            slow_turn.vy += 0x87;
        }
        shade = (frame << 12) / 15;
        flags = 8;
        scale.vx = scale.vy = scale.vz = (frame * 3 << 12) / 15 + 0x1000;
    } else {
        t->state = -1;
        return;
    }
    slow_place.t[0] = t->pos.vx;
    slow_place.t[1] = t->pos.vy;
    slow_place.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &slow_place, &m);
    frame = t->frame;
    if (frame >= 30) {
        /* turns it upright: its x eases to the world's, then the last morph's turn */
        if ((frame -= 30) < 15) {
            x.vx = ((frame << 12) + m.m[0][0] * (15 - frame)) / 15;
            x.vy = m.m[1][0] * (15 - frame) / 15;
            x.vz = m.m[2][0] * (15 - frame) / 15;
            VectorNormal(&x, &x);
            y.vx = m.m[0][1] * (15 - frame) / 15;
            m.m[0][0] = x.vx;
            m.m[1][0] = x.vy;
            m.m[2][0] = x.vz;
            y.vy = m.m[1][1];
            y.vz = m.m[2][1];
            VectorNormal(&y, &y);
            m.m[0][1] = y.vx;
            m.m[1][1] = y.vy;
            m.m[2][1] = y.vz;
            OuterProduct12(&x, &y, &z);
            VectorNormal(&z, &z);
            m.m[0][2] = z.vx;
            m.m[1][2] = z.vy;
            m.m[2][2] = z.vz;
        } else {
            m.m[0][0] = 0x1000;
            x.vx = 0x1000;
            m.m[2][0] = 0;
            x.vz = 0;
            m.m[1][0] = 0;
            x.vy = 0;
            y.vx = 0;
            y.vy = m.m[1][1];
            y.vz = m.m[2][1];
            VectorNormal(&y, &y);
            m.m[0][1] = y.vx;
            m.m[1][1] = y.vy;
            m.m[2][1] = y.vz;
            OuterProduct12(&x, &y, &z);
            VectorNormal(&z, &z);
            m.m[0][2] = z.vx;
            m.m[1][2] = z.vy;
            m.m[2][2] = z.vz;
            RotMatrixYXZ(&slow_turn, &turn);
            MulMatrix(&m, &turn);
        }
    }
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    slow_draw.flags = flags | 0x80;
    slow_draw.shade = shade;
    slow_packet = battle_draw_part(&slow_draw, D_801517C0->ot, 12, slow_packet);
    rot.vx = rot.vy = 0;
    rot.vz = -(t->frame << 8);
    RotMatrixYXZ(&rot, &turn);
    turn.t[0] = turn.t[1] = turn.t[2] = 0;
    CompMatrix(&m, &turn, &turn);
    SetRotMatrix(&turn);
    SetTransMatrix(&turn);
    SetFarColor(0, 0, 0);
    slow_draw_turned.flags = flags | 0x80;
    slow_draw_turned.shade = shade;
    slow_packet = battle_draw_part(&slow_draw_turned, D_801517C0->ot, 12, slow_packet);
    if (D_80062D98)
        return;
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void slow_flip_task(void)
{
    SlowTask *t = (SlowTask *)&D_80162978[D_8015169C];

    slow_packet = (unsigned int *)slow_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Starts the model fresh, beside the camera on the targets' far side, flying at their middle in 30 frames. */
void slow_begin(int targets, int attacker)
{
    SlowTask *t;
    SVECTOR from, dir;
    MATRIX m;
    VECTOR v;
    long flag;
    int *src, *dst;
    int i;

    battle_queue_tim(slow_texture, 0, 0, 0);
    battle_task_start(slow_flip_task);
    src = slow_model_orig;
    dst = slow_model;
    for (i = 0; i < 0x21E4; i += 4)
        *dst++ = *src++;
    slow_targets = targets;
    battle_targets_middle(targets, &slow_middle);
    t = (SlowTask *)&D_80162978[battle_task_start(slow_main_task)];
    RotTrans(&slow_middle, &v, &flag);
    if (v.vx < 0)
        from.vx = 2000;
    else
        from.vx = -2000;
    if (v.vy < 0)
        from.vy = 1000;
    else
        from.vy = -1000;
    from.vx -= D_800FA63C.m.t[0];
    from.vy -= D_800FA63C.m.t[1];
    from.vz = -D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &m);
    ApplyMatrixSV(&m, &from, &t->pos);
    dir.vx = t->vx = (slow_middle.vx - t->pos.vx) / 30;
    dir.vy = t->vy = (-(t->pos.vy + 1000) + slow_middle.vy) / 30;
    dir.vz = t->vz = (slow_middle.vz - t->pos.vz) / 30;
    battle_look_matrix(&dir, &slow_place);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x41);
}
