/* MAGIC/GAISHU.BIN: 0x801B0000-0x801B09E0, then its texture, two ring models, what the entry returns and the packet
 * buffers to 0x801CB444. At the targets' middle: sound 0x130/0x145 at frame 20, a wide ring spins up at 30 with the
 * fog going blue, lines rain down at it from frame 20 to 80 (fewer as it goes), a second ring spins up and away at
 * 40; the hits at 80. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* Every task of this file: a ring or a line at pos, a line turned by rot; the main task keeps the entry's arg. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short pad14[5];
    short arg;
} GaishuTask;

/* A LINE_G2 (libgpu's). */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} GaishuLine;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void SetLineG2(GaishuLine *p);
void func_80046848(void *p, int on); /* SetSemiTrans */
void AddPrim(void *ot, void *p);
int rand(void);

extern unsigned char gaishu_tim[];        /* the texture (a TIM) */
extern unsigned char gaishu_result[];        /* what the entry returns: a file of 16 sections */
extern SVECTOR gaishu_wide_ring_rot;                /* the wide ring's turn */
extern BattleDraw gaishu_wide_ring_draw;             /* the wide ring */
extern short gaishu_wide_ring_fade;                  /* how far it has faded in */
extern short gaishu_wide_ring_scale;                  /* its scale */
extern SVECTOR gaishu_ring_rot;                /* the second ring's turn */
extern BattleDraw gaishu_ring_draw;             /* the second ring; its scale grows from the frame */
extern short gaishu_ring_fade;                  /* how far it has faded in */
extern unsigned char gaishu_packets[2][0xC000]; /* the packets of this frame and the last */
extern GaishuLine *gaishu_packet;            /* the next free packet */
extern short gaishu_targets;                  /* the targets */
extern SVECTOR gaishu_middle;                /* their middle */

void gaishu_begin(int targets, int arg);

unsigned char *gaishu_start(int targets, int arg)
{
    gaishu_begin(targets, arg);
    return gaishu_result;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void gaishu_flip_task(void)
{
    GaishuTask *t = (GaishuTask *)&D_80162978[D_8015169C];

    gaishu_packet = (GaishuLine *)gaishu_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The wide ring: spins, grows for 30 frames then sinks, fading in over 8 and out from 43; 50 frames. */
void gaishu_wide_ring_task(void)
{
    GaishuTask *t = (GaishuTask *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    VECTOR scale;

    gaishu_wide_ring_rot.vy = t->frame << 7;
    RotMatrix(&gaishu_wide_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = gaishu_wide_ring_scale;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    gaishu_wide_ring_draw.shade = 0x1000 - gaishu_wide_ring_fade * 512;
    gaishu_packet = (GaishuLine *)battle_draw_part(&gaishu_wide_ring_draw, D_801517C0->ot, 12, (unsigned int *)gaishu_packet);
    if (D_80062D98)
        return;
    if (t->frame < 30)
        gaishu_wide_ring_scale += 600;
    else
        t->pos.vy -= 300;
    if (t->frame < 8)
        gaishu_wide_ring_fade++;
    if (t->frame >= 43)
        gaishu_wide_ring_fade--;
    if (++t->frame == 50)
        t->state = -1;
}

/* The second ring: spins and grows from 0x800 by 200 a frame, fading in over 8 and out from 44; 60 frames. */
void gaishu_ring_task(void)
{
    GaishuTask *t = (GaishuTask *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    VECTOR scale;

    gaishu_ring_rot.vy = t->frame << 5;
    RotMatrix(&gaishu_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 200 + 0x800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    gaishu_ring_draw.shade = 0x1000 - gaishu_ring_fade * 256;
    gaishu_packet = (GaishuLine *)battle_draw_part(&gaishu_ring_draw, D_801517C0->ot, 12, (unsigned int *)gaishu_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        gaishu_ring_fade += 2;
    if (t->frame >= 44)
        gaishu_ring_fade--;
    if (++t->frame == 60)
        t->state = -1;
}

/* A line falling at pos along rot: from 8000 out to 2000 out, shortening, black to grey; 10 frames. */
void gaishu_line_task(void)
{
    GaishuTask *t = (GaishuTask *)&D_80162978[D_8015169C];
    MATRIX m;
    SVECTOR from, to;
    long flag, p;
    GaishuLine *line;
    int z;

    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    from.vz = (10 - t->frame) * 800;
    from.vx = from.vy = 0;
    RotTransSV(&from, &from, &flag);
    to.vz = (10 - t->frame) * 200;
    to.vx = to.vy = 0;
    RotTransSV(&to, &to, &flag);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    line = gaishu_packet;
    SetLineG2(line);
    func_80046848(line, 1);
    z = RotTransPers(&from, (long *)&line->x0, &p, &flag);
    if (z > 0) {
        line->r0 = line->g0 = line->b0 = 0;
        line->r1 = line->g1 = line->b1 = 0x80;
        RotTransPers(&to, (long *)&line->x1, &p, &flag);
        AddPrim(D_801517C0->ot + (z >> 2), line);
        gaishu_packet = line + 1;
    }
    if (!D_80062D98 && ++t->frame == 10)
        t->state = -1;
}

/* The main task: the sound at 20, the wide ring and the fog at 30, lines from 20 to 80, the second ring at 40, the hits
 * at 80, the fog back at 100. */
void gaishu_main_task(void)
{
    GaishuTask *t = (GaishuTask *)&D_80162978[D_8015169C];
    GaishuTask *c;
    short i;
    SVECTOR unused[3]; /* the game's frame has 24 bytes it never uses */

#ifdef NATIVE
    if (D_80062D98)
        return;
#else
    {
        /* The game reads it as volatile here; a modern compiler won't take the redeclaration. */
        extern volatile unsigned char D_80062D98;

        if (D_80062D98)
            return;
    }
#endif
    if (t->frame == 20) {
        snd_request.id = 0x21;
        snd_request.arg[0] = battle_pan_of_targets(gaishu_targets);
        snd_request.arg[1] = 0x130;
        snd_request.arg[2] = 0x145;
        snd_submit_request();
    }
    if (t->frame == 30) {
        c = (GaishuTask *)&D_80162978[battle_task_start(gaishu_ring_task)];
        c->pos.vx = gaishu_middle.vx;
        c->pos.vy = gaishu_middle.vy;
        c->pos.vz = gaishu_middle.vz;
        D_800F5B70.g = 0;
        D_800F5B70.r = 0;
        D_800F5B70.b = 0x40;
        battle_ease_start(0x1000, 10);
    }
    if (t->frame >= 20 && t->frame < 80) {
        for (i = 0; i < (80 - t->frame) / 10; i++) {
            c = (GaishuTask *)&D_80162978[battle_task_start(gaishu_line_task)];
            c->pos.vx = gaishu_middle.vx;
            c->pos.vy = gaishu_middle.vy;
            c->pos.vz = gaishu_middle.vz;
            c->rot.vx = 0;
            c->rot.vy = rand() % 4096;
            c->rot.vz = 0;
        }
    }
    if (t->frame == 40) {
        c = (GaishuTask *)&D_80162978[battle_task_start(gaishu_wide_ring_task)];
        c->pos.vx = gaishu_middle.vx;
        c->pos.vy = gaishu_middle.vy;
        c->pos.vz = gaishu_middle.vz;
    }
    if (t->frame == 80) {
        for (i = 0; i < 10; i++) {
            if (gaishu_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 100) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

void gaishu_begin(int targets, int arg)
{
    battle_task_start(gaishu_flip_task);
    battle_queue_tim(gaishu_tim, 0, 0, 0);
    gaishu_targets = targets;
    battle_targets_middle(targets, &gaishu_middle);
    ((GaishuTask *)&D_80162978[battle_task_start(gaishu_main_task)])->arg = arg;
}
