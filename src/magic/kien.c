/* MAGIC/KIEN.BIN: 0x801B0000-0x801B09C4, then its texture, model, flipbooks and packet buffers. A puff flares just
 * ahead of the attacker's bone 8, then from frame 2 a slash flies from there to each target over 18 frames, opening up
 * and spinning as it grows with the attacker's size, and glowing from its frame 13; flashes burst at the target on
 * frames 11 to 15 and the hit comes at 16 as the target's flipbook plays. Sound 0x67. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* A target's task. */
typedef struct {
    short state, frame;
    SVECTOR from; /* the attacker's bone 8 */
    SVECTOR to;   /* the target's hit bone */
    short target, attacker;
} KienTarget;

/* The slash flying at vel; the puff, turned to the target; or a flash at the target, one of six flipbooks. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel; /* the puff's turn */
    short pad14;
    short attacker;
    short kind;
    short facing; /* the slash's */
} KienPart;

typedef struct {
    short state, frame;
} KienFlip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_start_actor_flipbook(int actor, int kind, int scale);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int ratan2(int y, int x);

extern unsigned char kien_texture[];          /* the texture */
extern int kien_puff_frames;                      /* the puff flipbook's frame count */
extern MATRIX kien_place_matrix;                   /* the puff's placing */
extern BattleSpriteSet kien_puff_sprite;          /* the puff's sprite */
extern BattleFlipbook *kien_flash_books[6];       /* the flashes' flipbooks */
extern BattleSpriteSet kien_flash_sprite;          /* the flashes' sprite */
extern short kien_slash_glow;                    /* the slash's glow */
extern BattleDraw kien_slash_draw;               /* the slash */
extern MATRIX kien_turn_matrix;                   /* the puff's turn */
extern unsigned char kien_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *kien_packet;                    /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void kien_flip_task(void)
{
    KienFlip *t = (KienFlip *)&D_80162978[D_8015169C];

    kien_packet = kien_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* battle_place_scaled, turned by rot. */
MATRIX *kien_place_turned(SVECTOR *pos, SVECTOR rot, short scale)
{
    VECTOR unused;
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)kien_place_matrix.t, &flag);
    kien_place_matrix.m[0][0] = kien_place_matrix.m[1][1] = kien_place_matrix.m[2][2] = scale;
    MulMatrix(&kien_place_matrix, &D_800FA63C.m);
    RotMatrixYXZ(&rot, &kien_turn_matrix);
    MulMatrix(&kien_place_matrix, &kien_turn_matrix);
    SetRotMatrix(&kien_place_matrix);
    SetTransMatrix(&kien_place_matrix);
    return &kien_place_matrix;
}

void kien_puff_task(void)
{
    KienPart *p = (KienPart *)&D_80162978[D_8015169C];

    kien_place_turned(&p->pos, p->vel, 0x1600);
    kien_puff_sprite.frame = p->frame;
    kien_packet = battle_draw_sprite_set(&kien_puff_sprite, D_801517C0->ot, 12, kien_packet);
    if (D_80062D98)
        return;
    if (++p->frame >= kien_puff_frames)
        p->state = -1;
}

void kien_flash_task(void)
{
    KienPart *f = (KienPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&f->pos, 0x3000, 0);
    kien_flash_sprite.frame = f->frame;
    kien_flash_sprite.data = (unsigned char *)kien_flash_books[f->kind];
    kien_packet = battle_draw_sprite_set(&kien_flash_sprite, D_801517C0->ot, 12, kien_packet);
    if (D_80062D98)
        return;
    if (++f->frame >= kien_flash_books[f->kind]->frames)
        f->state = -1;
}

/* Declared int though it returns nothing: the game keeps v0 live at its end. */
int kien_slash_task(void)
{
    MATRIX m;
    SVECTOR rot;
    VECTOR scale;
    short open;
    KienPart *s = (KienPart *)&D_80162978[D_8015169C];

    open = s->frame > 12 ? 12 : s->frame;
    rot.vx = (open << 10) / 12 + 0x400;
    rot.vy = s->facing;
    rot.vz = -s->frame << 9;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = ((open << 8) + 0x800) * D_801518E4[s->attacker].size / 600;
    ScaleMatrix(&m, &scale);
    m.t[0] = s->pos.vx;
    m.t[1] = s->pos.vy;
    m.t[2] = s->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    kien_slash_draw.shade = kien_slash_glow * 600;
    kien_slash_draw.flags = kien_slash_glow ? 0x88 : 0x80;
    kien_packet = battle_draw_part(&kien_slash_draw, D_801517C0->ot, 12, kien_packet);
    if (!D_80062D98) {
        s->pos.vx += s->vel.vx;
        s->pos.vy += s->vel.vy;
        s->pos.vz += s->vel.vz;
        if (s->frame >= 13)
            kien_slash_glow++;
        if (++s->frame == 18)
            s->state = -1;
    }
    FALL_OFF;
}

void kien_target_task(void)
{
    KienTarget *t = (KienTarget *)&D_80162978[D_8015169C];
    KienPart *p;
    MATRIX m;
    SVECTOR off, unused;
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (KienPart *)&D_80162978[battle_task_start(kien_puff_task)];
        p->vel.vx = 0;
        p->vel.vy = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        off.vx = off.vy = 0;
        off.vz = 200;
        RotMatrixYXZ(&p->vel, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&off, &off, &flag);
        p->pos.vx = t->from.vx + off.vx;
        p->pos.vy = t->from.vy + off.vy;
        p->pos.vz = t->from.vz + off.vz;
    }
    if (t->frame == 2) {
        p = (KienPart *)&D_80162978[battle_task_start((void (*)(void))kien_slash_task)];
        p->pos.vx = t->from.vx;
        p->pos.vy = t->from.vy;
        p->pos.vz = t->from.vz;
        p->vel.vx = (t->to.vx - t->from.vx) / 12;
        p->vel.vy = (t->to.vy - t->from.vy) / 12;
        p->vel.vz = (t->to.vz - t->from.vz) / 12;
        p->facing = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz) + 0x400;
        p->attacker = t->attacker;
    }
    if (t->frame == 16) {
        battle_start_actor_flipbook(t->target, 9, 0x1000);
        battle_queue_target_hit(t->target);
    }
    if (t->frame >= 11 && t->frame < 16) {
        for (i = 0; i < 2; i++) {
            p = (KienPart *)&D_80162978[battle_task_start(kien_flash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &p->pos);
            p->kind = rand() % 6;
        }
    }
    if (++t->frame == 40)
        t->state = -1;
}

void kien_target(int target, int attacker)
{
    SVECTOR unused;
    KienTarget *t = (KienTarget *)&D_80162978[battle_task_start(kien_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    t->attacker = attacker;
}

void kien_start(int targets, int attacker)
{
    battle_task_start(kien_flip_task);
    battle_queue_tim(kien_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kien_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x67, attacker, 0x40);
}
