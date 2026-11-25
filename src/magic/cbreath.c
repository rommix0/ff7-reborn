/* MAGIC/CBREATH.BIN: a breath from the attacker's mouth bone to each target, 4 frames apart: a widening cone and a
 * cloud of 200 dots drift to the target, a puff bursts there, then the hit with sound 0x95 and flashes on the target;
 * sound 0xB0 as it starts. */

#include "magic.h"

/* battle_scene.c's */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

/* Every task of the file: a target's breath (from pos, the attacker's mouth, to v, the target), the cone (turned by
 * v, as long as the breath), the mist and the puff (drifting by v), the flashes and the flip. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short ry; /* the mist's heading */
    short pad16;
    short length, grow;
    short target;
} CbreathTask;

/* A dot of the mist: its distance and angle around the mist's centre, and its age. */
typedef struct {
    short live, dist, angle, age;
} CbreathDot;

extern unsigned char cbreath_cone_model[]; /* the cone's model */
extern unsigned char cbreath_puff_model[]; /* the puff's model */
extern unsigned char cbreath_texture[]; /* the texture */
extern int cbreath_flash_frames; /* the flash's frames */
extern BattleSpriteSet cbreath_flash; /* the flash */
extern short cbreath_cone_shade; /* the cone's shade */
extern VECTOR cbreath_cone_scale; /* the cone's scale */
extern BattleDraw cbreath_cone; /* the cone */
extern short cbreath_puff_shade; /* the puff's shade */
extern BattleDraw cbreath_puff; /* the puff */
extern short cbreath_heading; /* the breath's heading */
extern CbreathDot cbreath_dots[200];
extern unsigned char cbreath_packets[2][0xC000];
extern unsigned int *cbreath_packet;

void cbreath_flip_task(void)
{
    CbreathTask *t = (CbreathTask *)&D_80162978[D_8015169C];

    cbreath_packet = (unsigned int *)cbreath_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void cbreath_flash_task(void)
{
    CbreathTask *t = (CbreathTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1000, 0);
    cbreath_flash.frame = t->frame;
    cbreath_packet = (unsigned int *)battle_draw_sprite_set(&cbreath_flash, D_801517C0->ot, 12, (POLY_FT4 *)cbreath_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= cbreath_flash_frames)
        t->state = -1;
}

CbreathDot *cbreath_new_dot(void)
{
    short i;

    for (i = 0; i < 200; i++) {
        if (!cbreath_dots[i].live) {
            cbreath_dots[i].live = 1;
            cbreath_dots[i].age = 0;
            return &cbreath_dots[i];
        }
    }
    return 0;
}

/* The dots spread out from the mist's line as they age, each a 1-pixel tile fading after 16 frames. */
void cbreath_draw_mist(CbreathTask *t)
{
    SVECTOR rot, v;
    MATRIX m;
    long p, flag;
    TILE_1 *tile;
    short i;
    int z, c;
    short shade;

    rot.vx = rot.vz = 0;
    rot.vy = t->ry;
    RotMatrixYXZ(&rot, &m);
    for (i = 0; i < 200; i++) {
        if (!cbreath_dots[i].live)
            continue;
        v.vx = (rcos(cbreath_dots[i].angle) * cbreath_dots[i].dist * cbreath_dots[i].age / 20 << 8) >> 20;
        v.vy = (rsin(cbreath_dots[i].angle) * cbreath_dots[i].dist * cbreath_dots[i].age / 20 << 8) >> 20;
        v.vz = 0;
        ApplyMatrixSV(&m, &v, &v);
        v.vx += t->pos.vx + t->v.vx * cbreath_dots[i].age;
        v.vy += t->pos.vy + t->v.vy * cbreath_dots[i].age;
        v.vz += t->pos.vz + t->v.vz * cbreath_dots[i].age;
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        tile = (TILE_1 *)cbreath_packet;
        SetTile1(tile);
        tile->code = 0x6A;
        z = RotTransPers(&v, (long *)&tile->x0, &p, &flag);
        if (cbreath_dots[i].age > 16)
            shade = 25 - cbreath_dots[i].age;
        else
            shade = 8;
        c = shade << 4;
        tile->r0 = c;
        tile->g0 = c;
        tile->b0 = c;
        AddPrim(&D_801517C0->ot[z >> 2], tile);
        cbreath_packet = (unsigned int *)(tile + 1);
    }
}

/* The mist: 8 new dots a frame for 19 frames, each turning and aging to 25. */
void cbreath_mist_task(void)
{
    CbreathTask *t = (CbreathTask *)&D_80162978[D_8015169C];
    CbreathDot *d;
    short i, live;

    cbreath_draw_mist(t);
    if (D_80062D98)
        return;
    if (t->grow)
        t->grow += 8;
    if (t->frame > 0 && t->frame < 20) {
        for (i = 0; i < 8; i++) {
            d = cbreath_new_dot();
            if (d) {
                d->dist = rand() % 512;
                d->angle = rand() & 0xFFF;
            }
        }
    }
    for (i = 0, live = 0; i < 200; i++) {
        if (!cbreath_dots[i].live)
            continue;
        cbreath_dots[i].angle -= 0x80;
        live++;
        if (++cbreath_dots[i].age == 25)
            cbreath_dots[i].live = 0;
    }
    if (++t->frame > 20 && !live)
        t->state = -1;
}

void cbreath_cone_task(void)
{
    CbreathTask *t = (CbreathTask *)&D_80162978[D_8015169C];
    MATRIX m, out;

    t->v.vx = -t->frame << 7;
    RotMatrixYXZ(&t->v, &m);
    cbreath_cone_scale.vy = t->length;
    cbreath_cone_scale.vx = cbreath_cone_scale.vz = 0x1A00;
    ScaleMatrix(&m, &cbreath_cone_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    cbreath_cone.shade = cbreath_cone_shade << 4;
    cbreath_packet = battle_draw_part(&cbreath_cone, D_801517C0->ot, 12, cbreath_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        cbreath_cone_shade++;
    if (t->frame > 25)
        cbreath_cone_shade--;
    if (++t->frame == 33)
        t->state = -1;
}

void cbreath_puff_task(void)
{
    MATRIX out;
    VECTOR scale;
    MATRIX m = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
    CbreathTask *t = (CbreathTask *)&D_80162978[D_8015169C];

    scale.vx = scale.vy = scale.vz = t->frame * 480;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    cbreath_puff.shade = cbreath_puff_shade * 512;
    SetFarColor(0, 0, 0);
    cbreath_packet = battle_draw_part(&cbreath_puff, D_801517C0->ot, 12, cbreath_packet);
    if (D_80062D98)
        return;
    t->pos.vy += 40;
    t->pos.vx += t->v.vx;
    t->pos.vz += t->v.vz;
    if (t->frame > 12)
        cbreath_puff_shade++;
    if (++t->frame == 20)
        t->state = -1;
}

void cbreath_breath_task(void)
{
    CbreathTask *t = (CbreathTask *)&D_80162978[D_8015169C];
    CbreathTask *n;
    SVECTOR d;
    short i, len;

    if (D_80062D98)
        return;
    if (!t->frame) {
        cbreath_heading = ratan2(t->v.vx - t->pos.vx, t->v.vz - t->pos.vz);
        n = (CbreathTask *)&D_80162978[battle_task_start(cbreath_mist_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->v.vx = (t->v.vx - t->pos.vx) / 20;
        n->v.vy = 0;
        n->v.vz = (t->v.vz - t->pos.vz) / 20;
        n->ry = cbreath_heading;
        n = (CbreathTask *)&D_80162978[battle_task_start(cbreath_cone_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->v.vz = 0x400;
        n->v.vy = cbreath_heading - 0x400;
        d.vx = t->v.vx - t->pos.vx;
        d.vz = t->v.vz - t->pos.vz;
        len = SquareRoot0(d.vx * d.vx + d.vz * d.vz);
        n->grow = n->length = len * 0x1500 / 2800;
    }
    if (t->frame == 20) {
        n = (CbreathTask *)&D_80162978[battle_task_start(cbreath_puff_task)];
        n->v.vx = rsin(cbreath_heading + 0x800) * 15U >> 11;
        n->v.vz = rcos(cbreath_heading + 0x800) * 15U >> 11;
        n->pos.vx = t->v.vx - n->v.vx * 10;
        n->pos.vy = t->v.vy + 400;
        n->pos.vz = t->v.vz - n->v.vz * 10;
    }
    if (t->frame == 40) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x95, t->target, 0x40);
    }
    if (t->frame > 36 && t->frame < 44) {
        for (i = 0; i < 2; i++) {
            n = (CbreathTask *)&D_80162978[battle_task_start(cbreath_flash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
            n->pos.vx += rand() % 1000 - 500;
            n->pos.vy += rand() % 1000 - 500;
            n->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++t->frame == 50)
        t->state = -1;
}

void cbreath_target(int target, int attacker)
{
    CbreathTask *t = (CbreathTask *)&D_80162978[battle_task_start(cbreath_breath_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
}

void cbreath_start(int targets, int attacker)
{
    short i;

    battle_task_start(cbreath_flip_task);
    battle_queue_tim(cbreath_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, cbreath_target);
    battle_play_effect_at_actor(0xB0, attacker, 0x40);
    for (i = 0; i < 200; i++)
        cbreath_dots[i].live = 0;
}
