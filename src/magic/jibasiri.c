/* MAGIC/JIBASIRI.BIN: 0x801B0000-0x801B1100, then its texture, sprites and models to 0x801C18F0, its packet buffers to
 * the end. Geki1's shock wave with a light: for each target the view brightens for 16 frames and dims, the wave runs
 * along the ground from the attacker's bone (sound 0x173), at the target 8 rocks burst out and a dome rises (sound
 * 0xFA), dust rises while the camera shakes, the hit at 12. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} JibasiriFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    JibasiriFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} JibasiriSprites;

/* A task's record. The wave: pos, v its step, 12 frames. A rock: pos, v its velocity, spin, kind its size. A puff,
 * a dust sprite, a dome: pos, kind its flipbook. A ring: v its foot, kind its step. A target's: v the target's bone,
 * 30 frames, the burst at 10, dust 7-13, the hit at 12. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target;
} JibasiriTask;

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern BattleVec D_801031E8; /* the point the camera looks at */
extern unsigned char jibasiri_texture[]; /* the texture */
extern int jibasiri_puff_frames; /* the puff's frames */
extern JibasiriSprites jibasiri_dust; /* dust */
extern JibasiriFlipbook *jibasiri_dust_books[2]; /* dust's two flipbooks */
extern JibasiriSprites jibasiri_puff; /* the puff */
extern JibasiriSprites jibasiri_rock; /* a rock */
extern SVECTOR jibasiri_ring_rot; /* the ring's turn */
extern BattleDraw jibasiri_ring_draw; /* the ring */
extern unsigned char jibasiri_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *jibasiri_packet; /* the next free packet */
extern SVECTOR jibasiri_attacker_bone; /* the attacker's bone */
extern BattleDraw jibasiri_dome_draw; /* the dome */
extern short jibasiri_light; /* the light's level */
extern VECTOR jibasiri_dome_scale; /* the dome's scale */

int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(JibasiriSprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes a short unmasked */

void jibasiri_begin(int targets, int attacker);

void jibasiri_start(int targets, int attacker)
{
    jibasiri_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void jibasiri_flip_task(void)
{
    JibasiriTask *t = (JibasiriTask *)&D_80162978[D_8015169C];

    jibasiri_packet = (unsigned int *)jibasiri_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void jibasiri_dust_task(void)
{
    JibasiriTask *s = (JibasiriTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, 0x2000, 0);
    jibasiri_dust.book = jibasiri_dust_books[s->kind];
    jibasiri_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&jibasiri_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == jibasiri_dust_books[s->kind]->frames)
        s->state = -1;
}

/* A dome of the blast: turning, swelling and dimming; 30 frames. */
void jibasiri_dome_task(void)
{
    JibasiriTask *t = (JibasiriTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX world, m;

    rot.vx = 0;
    rot.vy = t->frame << 6;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    jibasiri_dome_scale.vx = jibasiri_dome_scale.vz = (t->frame << 8) + 0x3000;
    jibasiri_dome_scale.vy = (t->frame << 8) + 0x2000;
    ScaleMatrix(&m, &jibasiri_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    jibasiri_dome_draw.shade = 0x80 - t->frame * 4;
    jibasiri_packet = battle_draw_part(&jibasiri_dome_draw, D_801517C0->ot, 12, jibasiri_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

void jibasiri_puff_task(void)
{
    JibasiriTask *s = (JibasiriTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    jibasiri_puff.frame = s->frame;
    jibasiri_packet = battle_draw_sprite_set(&jibasiri_puff, D_801517C0->ot, 12, jibasiri_packet);
    if (D_80062D98)
        return;
    if (++s->frame == jibasiri_puff_frames)
        s->state = -1;
}

/* A rock: bounces off the ground, spinning, dimming from its 8th frame; 15 frames. */
void jibasiri_rock_task(void)
{
    JibasiriTask *s = (JibasiriTask *)&D_80162978[D_8015169C];
    MATRIX m, scale;
    SVECTOR rot;
    long flag;
    short i, shade;
    int size;

    for (i = 0; i < 3; i++)
        scale.m[0][i] = scale.m[1][i] = scale.m[2][i] = 0;
    shade = 8;
    if (s->frame >= 7)
        shade = 15 - s->frame;
    rot.vx = rot.vy = 0;
    rot.vz = s->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&s->pos, (VECTOR *)scale.t, &flag);
    size = 0x2000;
    if (s->kind < 4)
        size = 0x1400;
    scale.m[2][2] = size;
    scale.m[1][1] = size;
    scale.m[0][0] = size;
    RotMatrixYXZ(&rot, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    jibasiri_rock.frame = s->kind;
    jibasiri_rock.code = shade == 8 ? 0x2C : 0x2E;
    jibasiri_rock.r = jibasiri_rock.g = jibasiri_rock.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&jibasiri_rock, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (s->pos.vy > 0) {
        s->pos.vy = 0;
        s->v.vy *= -1;
    }
    s->v.vy += 20;
    s->spin += 0x200;
    if (++s->frame == 15)
        s->state = -1;
}

/* A ring at the wave's foot, facing away from the attacker, growing with its step; 4 frames. */
void jibasiri_ring_task(void)
{
    JibasiriTask *t = (JibasiriTask *)&D_80162978[D_8015169C];
    MATRIX look, m, world;
    SVECTOR dir;
    VECTOR scale;

    dir.vx = t->v.vx - jibasiri_attacker_bone.vx;
    dir.vy = 0;
    dir.vz = t->v.vz - jibasiri_attacker_bone.vz;
    battle_look_matrix(&dir, &look);
    RotMatrixYXZ(&jibasiri_ring_rot, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = scale.vy = scale.vz = t->kind * 384 + 0xE00;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->v.vx;
    m.t[1] = 0;
    m.t[2] = t->v.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    jibasiri_ring_draw.shade = 0x60 - t->frame * 24;
    jibasiri_packet = battle_draw_part(&jibasiri_ring_draw, D_801517C0->ot, 12, jibasiri_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 4)
        t->state = -1;
}

/* The wave: a step a frame for 12, each leaving a ring, a rock and a puff. */
void jibasiri_wave_task(void)
{
    JibasiriTask *w = (JibasiriTask *)&D_80162978[D_8015169C];
    JibasiriTask *s;
    short a;

    if (D_80062D98)
        return;
    s = (JibasiriTask *)&D_80162978[battle_task_start(jibasiri_ring_task)];
    s->v.vx = w->pos.vx;
    s->v.vz = w->pos.vz;
    s->v.vy = 0;
    s->kind = w->frame;
    w->pos.vx += w->v.vx;
    w->pos.vz += w->v.vz;
    s = (JibasiriTask *)&D_80162978[battle_task_start(jibasiri_rock_task)];
    s->pos.vx = w->pos.vx;
    s->pos.vz = w->pos.vz;
    s->pos.vy = 0;
    a = rand() % 4096;
    s->v.vx = (unsigned)rcos(a) * 25 >> 10;
    s->v.vz = (unsigned)rsin(a) * 25 >> 10;
    s->v.vy = -rand() % 200 - 100;
    s->kind = rand() % 16 + 4;
    s = (JibasiriTask *)&D_80162978[battle_task_start(jibasiri_puff_task)];
    s->pos.vx = w->pos.vx + rand() % 600 - 300;
    s->pos.vz = w->pos.vz + rand() % 600 - 300;
    s->pos.vy = 0;
    if (++w->frame == 12)
        w->state = -1;
}

/* A target's: a light at the start, fading in to frame 16 and out after; the wave from the attacker's bone (sound
 * 0x173); at frame 10, 8 rocks burst out and a dome rises (sound 0xFA); dust rises while the camera shakes 7-13; the
 * hit at 12; 30 frames. */
void jibasiri_target_task(void)
{
    JibasiriTask *t = (JibasiriTask *)&D_80162978[D_8015169C];
    BattleTask *tasks = D_80162978;
    JibasiriTask *s;
    MATRIX unused_m; /* the game's frame has room for these */
    VECTOR unused_v;
    short i, a;

    D_80163C74 = battle_flash_view(jibasiri_light, 0, 0);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        jibasiri_light += 4;
    if (t->frame >= 15)
        jibasiri_light -= 4;
    if (!t->frame) {
        s = (JibasiriTask *)&tasks[battle_task_start(jibasiri_wave_task)];
        s->pos.vx = jibasiri_attacker_bone.vx;
        s->pos.vy = 0;
        s->pos.vz = jibasiri_attacker_bone.vz;
        s->v.vx = (t->v.vx - jibasiri_attacker_bone.vx) / 10;
        s->v.vz = (t->v.vz - jibasiri_attacker_bone.vz) / 10;
        s->v.vy = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x173;
        snd_submit_request();
    }
    if (t->frame == 10) {
        for (i = 0; i < 8; i++) {
            s = (JibasiriTask *)&D_80162978[battle_task_start(jibasiri_rock_task)];
            s->pos.vx = t->v.vx + rand() % 400 - 200;
            s->pos.vz = t->v.vz + rand() % 400 - 200;
            s->pos.vy = 0;
            a = rand() % 4096;
            s->v.vx = (unsigned)rcos(a) * 25 >> 10;
            s->v.vz = (unsigned)rsin(a) * 25 >> 10;
            s->v.vy = -rand() % 200 - 100;
            s->kind = rand() % 20;
        }
        s = (JibasiriTask *)&D_80162978[battle_task_start(jibasiri_dome_task)];
        s->pos.vx = t->v.vx;
        s->pos.vy = 0;
        s->pos.vz = t->v.vz;
        snd_request.id = 0x29;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0xFA;
        snd_submit_request();
    }
    if (t->frame >= 7 && t->frame < 14) {
        s = (JibasiriTask *)&D_801621F0[battle_task60_start(jibasiri_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + rand() % 1200 - 600;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = 0;
        s = (JibasiriTask *)&D_801621F0[battle_task60_start(jibasiri_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1600 - 800;
        s->pos.vy = t->v.vy + rand() % 1600 - 800;
        s->pos.vz = t->v.vz + rand() % 1600 - 800;
        s->kind = 1;
        D_801031E8.y += 32 - t->frame % 2 * 64; /* the camera shakes */
    }
    if (t->frame == 12)
        battle_queue_target_hit(t->target);
    if (++t->frame == 30)
        t->state = -1;
}

void jibasiri_target(int target, int attacker)
{
    JibasiriTask *t = (JibasiriTask *)&D_80162978[battle_task_start(jibasiri_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &jibasiri_attacker_bone);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
}

void jibasiri_begin(int targets, int attacker)
{
    battle_task_start(jibasiri_flip_task);
    battle_queue_tim(jibasiri_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, jibasiri_target);
}
