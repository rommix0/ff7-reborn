/* MAGIC/SHINRA.BIN: 0x801B0000-0x801B09F0, then its texture, models and draw records to 0x801BC8C0, and its packet
 * buffers (zeros in the file) to 0x801CC8D0. From frame 40 a model rises at the attacker's bone, turned toward the
 * targets' middle, swelling and spinning; from 45 its 122 vertices morph in 4 frames and it stretches up, rings
 * spread on the ground under the attacker every 10 frames, and at 85 a flash (red and cyan, fading) goes off; the
 * targets are hit at frame 155. Sounds 0x136, 0x176. The effect holds the camera (D_800FAFDC) for its 185 frames. */

#include "magic.h"

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short angle; /* the turn about y toward the targets */
    short pad16[4];
    short attacker;
} ShinraTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_ease_start(int to, int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the far colour */
extern unsigned char D_800FAFDC; /* set while the effect holds the battle's camera */

extern unsigned char shinra_texture[]; /* the texture */
extern SVECTOR shinra_model_vertices[122]; /* the model's vertices, morphed */
extern SVECTOR shinra_morph_from[122], shinra_morph_to[122]; /* what they morph from and to */
extern unsigned char shinra_result[]; /* handed back to BATTLE.X */
extern SVECTOR shinra_ring_rot; /* the ring's turn */
extern BattleDraw shinra_ring_draw; /* the ring */
extern short shinra_model_shade; /* the model's shade */
extern VECTOR shinra_model_scale; /* its scale */
extern SVECTOR shinra_model_rot; /* its turn */
extern BattleDraw shinra_model_draw; /* the model */
extern short shinra_flash_red, shinra_flash_cyan; /* the flash's red, and the cyan added to all three */
extern unsigned char shinra_packets[2][0x8000]; /* the packets of this frame and the last */
extern void *shinra_packet; /* the next free packet */
extern short shinra_targets; /* the targets */
extern SVECTOR shinra_middle; /* their middle */

void shinra_begin(int targets, int attacker);

void *shinra_start(int targets, int attacker)
{
    shinra_begin(targets, attacker);
    return shinra_result;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void shinra_flip_task(void)
{
    ShinraTask *t = (ShinraTask *)&D_80162978[D_8015169C];

    shinra_packet = shinra_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A ring on the ground, shrinking and fading, 20 frames. */
void shinra_ring_task(void)
{
    ShinraTask *t = (ShinraTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&shinra_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = 0x6000 - t->frame * 1200;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    shinra_ring_draw.shade = 0x1000 - t->frame * 200;
    shinra_packet = battle_draw_part(&shinra_ring_draw, D_801517C0->ot, 12, shinra_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The model: spinning, swelling over 40 frames, morphing on 45-48 and stretching up to 70, then thinning; see-through
 * from 80, 90 frames. */
void shinra_model_task(void)
{
    ShinraTask *t = (ShinraTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR *from, *to, *v, *f, *g, *o;
    short i, k;

    shinra_model_rot.vy = t->frame * 64;
    RotMatrix(&shinra_model_rot, &m);
    RotMatrixY(t->angle, &m);
    ScaleMatrix(&m, &shinra_model_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    shinra_model_draw.shade = shinra_model_shade;
    shinra_packet = battle_draw_part(&shinra_model_draw, D_801517C0->ot, 12, shinra_packet);
    if (D_80062D98)
        return;
    if (t->frame < 40)
        shinra_model_scale.vx = shinra_model_scale.vy = shinra_model_scale.vz = rsin(t->frame * 25) * 3600 >> 12;
    if (t->frame >= 45 && t->frame < 70) {
        k = t->frame - 45;
        if (k < 4) {
            from = shinra_morph_from;
            to = shinra_morph_to;
            v = shinra_model_vertices;
            for (i = 0; i < 122; i++) {
                f = &from[i];
                g = &to[i];
                o = &v[i];
                o->vx = f->vx + (g->vx - f->vx) * k / 4;
                o->vy = f->vy + (g->vy - f->vy) * k / 4;
                o->vz = f->vz + (g->vz - f->vz) * k / 4;
            }
        } else
            shinra_model_scale.vy += 800;
    }
    if (t->frame >= 70)
        shinra_model_scale.vx = shinra_model_scale.vz -= 180;
    if (t->frame == 80)
        shinra_model_draw.flags |= 8;
    if (++t->frame == 90)
        t->state = -1;
}

/* The flash: cyan up over frames 30-39 and down before and after, red fading; 86 frames. */
void shinra_flash_task(void)
{
    ShinraTask *t = (ShinraTask *)&D_80162978[D_8015169C];
    short red;

    red = shinra_flash_red + shinra_flash_cyan;
    if (red > 240)
        red = 240;
    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(red, shinra_flash_cyan, shinra_flash_cyan);
    if (D_80062D98)
        return;
    if (t->frame < 30)
        shinra_flash_cyan -= 8;
    if (t->frame >= 30 && t->frame < 40)
        shinra_flash_cyan += 24;
    if (t->frame >= 55)
        shinra_flash_cyan -= 8;
    if (shinra_flash_red > 0)
        shinra_flash_red -= 6;
    if (++t->frame == 86)
        t->state = -1;
}

/* The effect's run, 185 frames. */
void shinra_main_task(void)
{
    ShinraTask *t = (ShinraTask *)&D_80162978[D_8015169C];
    ShinraTask *n;
    MATRIX unused; /* stack the game reserves and never uses */
    SVECTOR unused2[3];
    short i;

    if (D_80062D98)
        return;
    if (t->frame == 40) {
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &t->pos);
        t->pos.vy -= 200;
        t->angle = ratan2(shinra_middle.vx - t->pos.vx, shinra_middle.vz - t->pos.vz);
        n = (ShinraTask *)&D_80162978[battle_task_start(shinra_model_task)];
        n->angle = t->angle;
        n->vel.vx = (unsigned)(rsin(t->angle) * 15) >> 9;
        n->vel.vz = (unsigned)(rcos(t->angle) * 15) >> 9;
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->pos.vx += n->vel.vx * 3;
        n->pos.vz += n->vel.vz * 3;
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 24;
        battle_ease_start(0x1000, 40);
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x136, t->attacker, 0);
    }
    if (t->frame >= 40 && t->frame < 70 && !(t->frame % 10)) {
        n = (ShinraTask *)&D_80162978[battle_task_start(shinra_ring_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz;
    }
    if (t->frame == 85) {
        battle_task_start(shinra_flash_task);
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x176, t->attacker, 0);
    }
    if (t->frame == 155) {
        for (i = 0; i < 10; i++) {
            if (shinra_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 185) {
        battle_ease_start(0, 10);
        D_800FAFDC = 0;
        t->state = -1;
    }
}

void shinra_begin(int targets, int attacker)
{
    battle_task_start(shinra_flip_task);
    battle_queue_tim(shinra_texture, 0, 0, 0);
    shinra_targets = targets;
    battle_targets_middle(targets, &shinra_middle);
    ((ShinraTask *)&D_80162978[battle_task_start(shinra_main_task)])->attacker = attacker;
    D_800FAFDC = 1;
}
