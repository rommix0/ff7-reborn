/* MAGIC/LASBOSS2.BIN: 0x801B0000-0x801B19FC, then its texture, models, sprites, the streaks and the packet buffers to
 * 0x801E5F04. A 350-frame scene: the stage and every actor fade out, two flickering sprites and then rings, glows and
 * a pulsing model gather far in front of the camera (sounds 0x28F, 0x182, 0x145), flashing the view white; at frame
 * 200 rings and a field of streaks rushing at the camera; the actors come back at 320 and the targets are hit at 330.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"
#include "sound.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file: pos and its sprite or model (kind its frames, or a ring's spin), a scale and a level (a
 * colour or how far it fades); the main task's mid the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR mid;
    short kind;
    short pad16;
    short scale;
    short level;
} LasbossTask;

/* A streak rushing at the camera: 30 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[4];
} LasbossStreak;

/* The scene's far colour. */
extern struct {
    unsigned char r, g, b;
} D_800F5B70;

extern unsigned char D_800F8380; /* 7: the scene fades */
extern unsigned char D_800FAFDC; /* set while the effect holds the battle's camera */
extern void *D_80163C74;

int rand(void);
int rsin(int a);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(int x, int y);
void SetTile1(void *p);
void func_80046848(void *p, int on); /* SetSemiTrans */
void battle_queue_tim(void *tim, short page, short x, short y);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */
BattleHitRequest *battle_new_hit_request(int kind);
void battle_wait_flag(void);

extern unsigned char lasboss2_texture[];     /* the texture */
extern BattleSpriteSet lasboss2_sprite;     /* the two sprites at the start */
extern SVECTOR lasboss2_sprite_turn;             /* their turn */
extern unsigned char *lasboss2_sprite_books[];    /* their flipbooks */
extern SVECTOR lasboss2_pulse_turn;             /* the pulsing model's turn */
extern BattleDraw lasboss2_pulse_draw;          /* the pulsing model */
extern SVECTOR lasboss2_swell_turn;             /* the swelling model's turn */
extern BattleDraw lasboss2_swell_draw;          /* the swelling model */
extern BattleSpriteSet lasboss2_spark;     /* a spark */
extern SVECTOR lasboss2_spark_turn;             /* its turn */
extern unsigned char *lasboss2_spark_books[];    /* its flipbooks */
extern SVECTOR lasboss2_rise_turn;             /* a rising model's turn */
extern BattleDraw lasboss2_rise_draw;          /* a rising model */
extern SVECTOR lasboss2_grow_turn;             /* a growing model's turn */
extern BattleDraw lasboss2_grow_draw;          /* a growing model */
extern SVECTOR lasboss2_flash_turn;             /* the flash's model's turn */
extern BattleDraw lasboss2_flash_draw;          /* the flash's model */
extern BattleSpriteSet lasboss2_ring;     /* a turning ring */
extern SVECTOR lasboss2_ring_turn;             /* its turn */
extern BattleSpriteSet lasboss2_big_ring;     /* the big ring */
extern SVECTOR lasboss2_big_ring_turn;             /* its turn */
extern BattleSpriteSet lasboss2_glow;     /* the turning glow */
extern SVECTOR lasboss2_glow_turn;             /* its turn */
extern BattleSpriteSet lasboss2_small_glow;     /* the small glow */
extern SVECTOR lasboss2_small_glow_turn;             /* its turn */
extern MATRIX lasboss2_streak_view;              /* the streaks' view */
extern short lasboss2_next_grow;               /* the next growing model's place */
extern short lasboss2_grow_places[];             /* the growing models' places across */
extern MATRIX lasboss2_matrix;              /* a sprite's or model's matrix */
extern LasbossStreak lasboss2_streaks[100];
extern unsigned char lasboss2_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *lasboss2_packet;                    /* the next free packet */
extern short lasboss2_saved_flags[10];               /* the actors' flags, kept while they're hidden */
extern int lasboss2_targets;                     /* the targets */

void lasboss2_begin(int targets, int attacker);

void lasboss2_start(int targets, int attacker)
{
    lasboss2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void lasboss2_flip_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_packet = lasboss2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Places what's drawn next at pos, turned by rot and scaled. */
MATRIX *lasboss2_place_turned(SVECTOR *pos, SVECTOR *rot, short scale)
{
    VECTOR s;

    RotMatrixYXZ(rot, &lasboss2_matrix);
    s.vx = s.vy = s.vz = scale;
    ScaleMatrix(&lasboss2_matrix, &s);
    lasboss2_matrix.t[0] = pos->vx;
    lasboss2_matrix.t[1] = pos->vy;
    lasboss2_matrix.t[2] = pos->vz;
    SetRotMatrix(&lasboss2_matrix);
    SetTransMatrix(&lasboss2_matrix);
    return &lasboss2_matrix;
}

/* One of the two sprites at the start: brightens over 16 frames, 190 frames. */
void lasboss2_sprite_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_sprite_turn, 0x1000);
    lasboss2_sprite.r = lasboss2_sprite.g = lasboss2_sprite.b = t->level << 3;
    lasboss2_sprite.data = lasboss2_sprite_books[t->kind];
    lasboss2_packet = battle_draw_sprite_set(&lasboss2_sprite, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        t->level++;
    if (++t->frame == 190)
        t->state = -1;
}

/* The pulsing model: growing, brightening, 15 frames. */
void lasboss2_pulse_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_pulse_turn, t->frame * 1000);
    SetFarColor(0, 0, 0);
    lasboss2_pulse_draw.shade = t->frame * 0x111;
    lasboss2_packet = battle_draw_part(&lasboss2_pulse_draw, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The swelling model: its scale a sine, 60 frames. */
void lasboss2_swell_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_swell_turn, rsin(t->frame * 34) >> 2);
    SetFarColor(0, 0, 0);
    lasboss2_packet = battle_draw_part(&lasboss2_swell_draw, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 60)
        t->state = -1;
}

/* A spark: shrinking, 15 frames. */
void lasboss2_spark_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_spark_turn, 0x800 - t->frame * 136);
    lasboss2_spark.data = lasboss2_spark_books[t->kind];
    lasboss2_packet = battle_draw_sprite_set(&lasboss2_spark, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* A rising model: grows for 8 frames, then fades, 16 frames. */
void lasboss2_rise_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_rise_turn, t->scale);
    SetFarColor(0, 0, 0);
    lasboss2_rise_draw.shade = t->level * 512;
    lasboss2_packet = battle_draw_part(&lasboss2_rise_draw, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        t->scale += 0x80;
    if (t->frame >= 8)
        t->level++;
    if (++t->frame == 16)
        t->state = -1;
}

/* A growing model: 30 frames. */
void lasboss2_grow_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_grow_turn, t->scale);
    SetFarColor(0, 0, 0);
    lasboss2_packet = battle_draw_part(&lasboss2_grow_draw, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        t->scale += 0x100;
    if (++t->frame == 30)
        t->state = -1;
}

/* The flash: a model swelling for 16 frames and shrinking from 32, the view going white with it; 64 frames. */
void lasboss2_flash_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];
    short white;

    lasboss2_place_turned(&t->pos, &lasboss2_flash_turn, t->scale);
    SetFarColor(0, 0, 0);
    lasboss2_packet = battle_draw_part(&lasboss2_flash_draw, D_801517C0->ot, 12, lasboss2_packet);
    white = t->scale / 65;
    D_80163C74 = battle_flash_view(white, white, white);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        t->scale += 0x400;
    if (t->frame >= 32)
        t->scale -= 0x200;
    if (++t->frame == 64)
        t->state = -1;
}

/* A turning ring: brightens over 16 frames, 160 frames. */
void lasboss2_ring_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_ring_turn.vz = t->frame * t->kind + t->kind * 768;
    lasboss2_place_turned(&t->pos, &lasboss2_ring_turn, 0x2000);
    lasboss2_ring.r = lasboss2_ring.g = lasboss2_ring.b = t->level * 4;
    lasboss2_packet = battle_draw_sprite_set(&lasboss2_ring, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        t->level++;
    if (++t->frame == 160)
        t->state = -1;
}

/* The big ring: fades from frame 88, 120 frames. */
void lasboss2_big_ring_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_big_ring_turn, 0x2000);
    lasboss2_big_ring.r = lasboss2_big_ring.g = lasboss2_big_ring.b = t->level;
    lasboss2_packet = battle_draw_sprite_set(&lasboss2_big_ring, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 88)
        t->level -= 2;
    if (++t->frame == 120)
        t->state = -1;
}

/* The turning glow: fades from frame 88, 120 frames. */
void lasboss2_glow_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_glow_turn.vz = -t->frame * 6;
    lasboss2_place_turned(&t->pos, &lasboss2_glow_turn, 0x3000);
    lasboss2_glow.r = lasboss2_glow.g = lasboss2_glow.b = t->level;
    lasboss2_packet = battle_draw_sprite_set(&lasboss2_glow, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 88)
        t->level -= 2;
    if (++t->frame == 120)
        t->state = -1;
}

/* The small glow: fades from frame 88, 120 frames. */
void lasboss2_small_glow_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];

    lasboss2_place_turned(&t->pos, &lasboss2_small_glow_turn, 0x1800);
    lasboss2_small_glow.r = lasboss2_small_glow.g = lasboss2_small_glow.b = t->level;
    lasboss2_packet = battle_draw_sprite_set(&lasboss2_small_glow, D_801517C0->ot, 12, lasboss2_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 88)
        t->level -= 4;
    if (++t->frame == 120)
        t->state = -1;
}

/* Starts a streak far ahead at random across the view. */
void lasboss2_new_streak(void)
{
    short i;

    for (i = 0; i < 100; i++) {
        if (!lasboss2_streaks[i].state) {
            rand();
            lasboss2_streaks[i].state = 1;
            lasboss2_streaks[i].frame = 0;
            lasboss2_streaks[i].pos.vx = rand() % 3000 - 1500;
            lasboss2_streaks[i].pos.vy = rand() % 3000 - 1500;
            lasboss2_streaks[i].pos.vz = 12000;
            return;
        }
    }
}

/* The streaks: a dot each, 4 new a frame, rushing at the camera; fades from frame 88, 120 frames. */
void lasboss2_streaks_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];
    long ox, oy, z, flag;
    TILE_1 *p;
    int otz;
    short i;

    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(160, 90);
    SetRotMatrix(&lasboss2_streak_view);
    SetTransMatrix(&lasboss2_streak_view);
    for (i = 0; i < 100; i++) {
        if (lasboss2_streaks[i].state != 1)
            continue;
        p = lasboss2_packet;
        otz = RotTransPers(&lasboss2_streaks[i].pos, (long *)&p->x0, &z, &flag);
        if (otz > 0) {
            SetTile1(p);
            func_80046848(p, 1);
            p->r0 = p->g0 = p->b0 = t->level;
            AddPrim(&D_801517C0->ot[otz >> 2], p);
            lasboss2_packet = p + 1;
        }
    }
    SetGeomOffset(ox, oy);
    if (D_80062D98)
        return;
    for (i = 0; i < 4; i++)
        lasboss2_new_streak();
    for (i = 0; i < 100; i++) {
        if (lasboss2_streaks[i].state) {
            lasboss2_streaks[i].pos.vz -= 400;
            if (++lasboss2_streaks[i].frame == 30)
                lasboss2_streaks[i].state = 0;
        }
    }
    if (t->frame >= 88)
        t->level -= 4;
    if (++t->frame == 120)
        t->state = -1;
}

/* The scene: hides the stage and the actors, starts each part at its frame, brings them back and hits the targets. */
void lasboss2_main_task(void)
{
    LasbossTask *t = (LasbossTask *)&D_80162978[D_8015169C];
    LasbossTask *s;
    BattleHitRequest *r;
    short i;
    SVECTOR unused[6]; /* the game's frame has room for them; nothing touches them */

    if (D_80062D98)
        return;
    if (t->frame == 10) {
        D_800F8380 |= 7;
        for (i = 0; i < 10; i++) {
            lasboss2_saved_flags[i] = D_801518E4[i].flags25;
            D_801518E4[i].flags25 |= 2;
        }
        r = battle_new_hit_request(7);
        r->x10 = 0x1B;
        r->dest = lasboss2_texture;
    }
    if (t->frame == 10) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_sprite_task)];
        s->pos.vx = -1600;
        s->pos.vy = -800;
        s->pos.vz = 5000;
        s->kind = 0;
        s->level = 0;
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_sprite_task)];
        s->pos.vx = 320;
        s->pos.vy = -1150;
        s->pos.vz = 5000;
        s->kind = 1;
        s->level = 0;
    }
    if (t->frame == 40) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_pulse_task)];
        s->pos.vx = 0;
        s->pos.vy = -300;
        s->pos.vz = 4800;
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_swell_task)];
        s->pos.vx = 0;
        s->pos.vy = -300;
        s->pos.vz = 4800;
        for (i = 0; i < 2; i++) {
            s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_ring_task)];
            s->pos.vx = 0;
            s->pos.vy = -300;
            s->pos.vz = 4800;
            s->kind = -(i * 4 + 8);
            s->level = 0;
        }
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x28F;
        snd_submit_request();
    }
    if (t->frame >= 80 && t->frame < 140 && !(t->frame % 2)) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_spark_task)];
        s->pos.vx = rand() % 400 - 200;
        s->pos.vy = rand() % 400 - 500;
        s->pos.vz = 4800;
        s->kind = rand() % 2;
    }
    if (t->frame >= 120 && t->frame < 160 && !(t->frame % 3)) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_rise_task)];
        s->pos.vx = rand() % 800 - 400;
        s->pos.vy = rand() % 800 - 700;
        s->pos.vz = 4800;
        s->scale = s->level = 0;
    }
    if (t->frame >= 168 && t->frame < 176 && !(t->frame % 2)) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_grow_task)];
        s->pos.vx = lasboss2_grow_places[lasboss2_next_grow++] - 600;
        s->pos.vy = rand() % 800 - 700;
        s->pos.vz = 4800;
        s->scale = 0;
    }
    if (t->frame == 180) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_flash_task)];
        s->pos.vx = 0;
        s->pos.vy = -300;
        s->pos.vz = 4800;
        s->scale = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x182;
        snd_submit_request();
    }
    if (t->frame == 196) {
        battle_wait_flag();
        battle_queue_tim(lasboss2_texture, 0, 0, 0);
    }
    if (t->frame == 200) {
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_big_ring_task)];
        s->pos.vx = 0;
        s->pos.vy = -300;
        s->pos.vz = 5000;
        s->level = 0x40;
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_glow_task)];
        s->pos.vx = 0;
        s->pos.vy = -300;
        s->pos.vz = 5000;
        s->level = 0x40;
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_small_glow_task)];
        s->pos.vx = 50;
        s->pos.vy = -400;
        s->pos.vz = 4800;
        s->level = 0x80;
        s = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_streaks_task)];
        s->level = 0x80;
    }
    if (t->frame == 245) {
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x145;
        snd_submit_request();
    }
    if (t->frame == 320) {
        D_800F8380 &= 0xF8;
        for (i = 0; i < 10; i++) {
            D_801518E4[i].flags25 = lasboss2_saved_flags[i];
            D_801518E4[i].flags3E |= 4;
        }
        battle_ease_start(0, 16);
    }
    if (t->frame == 330) {
        for (i = 0; i < 10; i++) {
            if ((lasboss2_targets >> i) & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 350) {
        D_800FAFDC = 0;
        t->state = -1;
    }
}

void lasboss2_begin(int targets, int attacker)
{
    LasbossTask *t;
    short i;

    battle_task_start(lasboss2_flip_task);
    lasboss2_targets = targets;
    battle_queue_tim(lasboss2_texture, 0, 0, 0);
    t = (LasbossTask *)&D_80162978[battle_task_start(lasboss2_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->mid);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0x1000, 16);
    for (i = 0; i < 10; i++)
        D_801518E4[i].flags3E |= 2;
    for (i = 0; i < 100; i++)
        lasboss2_streaks[i].state = 0;
    snd_request.id = 0x29;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = 0x28C;
    snd_submit_request();
    D_800FAFDC = 1;
}
