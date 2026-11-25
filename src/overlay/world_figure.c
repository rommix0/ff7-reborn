/* WORLD/WORLD.BIN, the world map's model code: 0x800BFBF0-0x800C65EC (its data follows to 0x800C80C0, then bss).
 * FIELD.BIN's model code (field.c has the same functions) with WORLD's globals. */

#include "world.h"

int func_80043CC0(void);                     /* GetGraphType */
void func_80044000(RECT *r, void *p);        /* LoadImage */
int SquareRoot0(int a);
int VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);

#define getTPage(tp, abr, x, y)                                                                                        \
    (func_80043CC0() == 1 || func_80043CC0() == 2                                                                      \
         ? (((tp) & 3) << 9) | (((abr) & 3) << 7) | (((y) & 0x300) >> 3) | (((x) & 0x3FF) >> 6)                        \
         : (((tp) & 3) << 7) | (((abr) & 3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2))
#define getClut(x, y) (((y) << 6) | (((x) >> 4) & 0x3F))
#define setSemiTrans(p, abe) ((abe) ? setcode(p, (p)->code | 2) : setcode(p, (p)->code & ~2))

/* libgte's inline macros as the field has them: straight from a pointer's register (_r), single GTE moves and
 * commands; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mtc2(reg, v) gte_write(reg, (v))
#else
#define gte_mtc2(reg, v) __asm__ volatile("mtc2 %z0, $" #reg : : "rJ"(v))
#endif
#ifdef NATIVE
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_mfc2_nop(reg) ((int)gte_read(reg))
#define gte_rtps() gte_cmd(0x180001)
#define gte_gpl0() gte_cmd(0x1A0003E)
#define gte_op(cmd) gte_cmd((cmd) & 0x1FFFFFF)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#define gte_stsv_r(v)                                                                                                  \
    (((short *)(v))[0] = gte_read(9), ((short *)(v))[1] = gte_read(10), ((short *)(v))[2] = gte_read(11))
#define gte_SetBackColor(r, g, b)                                                                                      \
    (gte_write_ctrl(13, (r) << 4), gte_write_ctrl(14, (g) << 4), gte_write_ctrl(15, (b) << 4))
#define gte_SetColorMatrix_r(r)                                                                                        \
    (gte_write_ctrl(16, ((unsigned int *)(r))[0]), gte_write_ctrl(17, ((unsigned int *)(r))[1]),                       \
     gte_write_ctrl(18, ((unsigned int *)(r))[2]), gte_write_ctrl(19, ((unsigned int *)(r))[3]),                       \
     gte_write_ctrl(20, ((unsigned int *)(r))[4]))
#define gte_SetLightMatrix_r(r)                                                                                        \
    (gte_write_ctrl(8, ((unsigned int *)(r))[0]), gte_write_ctrl(9, ((unsigned int *)(r))[1]),                         \
     gte_write_ctrl(10, ((unsigned int *)(r))[2]), gte_write_ctrl(11, ((unsigned int *)(r))[3]),                       \
     gte_write_ctrl(12, ((unsigned int *)(r))[4]))
#define gte_ldclmv_r(m) gte_ldclmv(m)
#define gte_ldlv0_r(v) gte_ldlv0(v)
#define gte_stclmv_r(m) gte_stclmv(m)
#define gte_stlvl_r(v) gte_stlvl(v)
#define gte_ldrgb_r(p) gte_write(6, *(unsigned int *)(p))
#define gte_nccs() gte_cmd(0x108041B)
#define gte_strgb(reg, p) (*(unsigned int *)(p) = gte_read(reg))
#define gte_ldir0(v) gte_write(8, (v))
#define gte_ldmac(r, g, b) (gte_write(25, (r)), gte_write(26, (g)), gte_write(27, (b)))
#define gte_SetRotTrans(r) (gte_SetRotMatrix(r), gte_SetTransMatrix(r))
#define gte_strgb2_r(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_stsxy_r(p) (*(int *)(p) = gte_read(14))
#define gte_stsz_r(p) (*(int *)(p) = gte_read(19))
#else
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $0\n"                                                                                  \
                     "ctc2 $13, $1\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $2\n"                                                                                  \
                     "ctc2 $13, $3\n"                                                                                  \
                     "ctc2 $14, $4"                                                                                    \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\n"                                                                                \
                     "lw $13, 24(%0)\n"                                                                                \
                     "ctc2 $12, $5\n"                                                                                  \
                     "lw $14, 28(%0)\n"                                                                                \
                     "ctc2 $13, $6\n"                                                                                  \
                     "ctc2 $14, $7"                                                                                    \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_mfc2_nop(reg)                                                                                              \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_gpl0() __asm__ volatile("nop\nnop\n.word 0x4BA0003E")
#define gte_op(cmd) __asm__ volatile("nop\nnop\n.word " #cmd)
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
#define gte_stsv_r(v)                                                                                                  \
    __asm__ volatile("mfc2 $12, $9\nmfc2 $13, $10\nmfc2 $14, $11\nsh $12, 0(%0)\nsh $13, 2(%0)\nsh $14, 4(%0)"        \
                     :                                                                                                 \
                     : "r"(v)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_SetBackColor(r, g, b)                                                                                      \
    __asm__ volatile("sll $12, %0, 4\n"                                                                                \
                     "sll $13, %1, 4\n"                                                                                \
                     "sll $14, %2, 4\n"                                                                                \
                     "ctc2 $12, $13\n"                                                                                 \
                     "ctc2 $13, $14\n"                                                                                 \
                     "ctc2 $14, $15"                                                                                   \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetColorMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $16\n"                                                                                 \
                     "ctc2 $13, $17\n"                                                                                 \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $18\n"                                                                                 \
                     "ctc2 $13, $19\n"                                                                                 \
                     "ctc2 $14, $20"                                                                                   \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetLightMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $8\n"                                                                                  \
                     "ctc2 $13, $9\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $10\n"                                                                                 \
                     "ctc2 $13, $11\n"                                                                                 \
                     "ctc2 $14, $12"                                                                                   \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldclmv_r(m)                                                                                                \
    __asm__ volatile("lhu $12, 0(%0)\n"                                                                                \
                     "lhu $13, 6(%0)\n"                                                                                \
                     "lhu $14, 12(%0)\n"                                                                               \
                     "mtc2 $12, $9\n"                                                                                  \
                     "mtc2 $13, $10\n"                                                                                 \
                     "mtc2 $14, $11"                                                                                   \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldlv0_r(v)                                                                                                 \
    __asm__ volatile("lhu $13, 4(%0)\n"                                                                                \
                     "lhu $12, 0(%0)\n"                                                                                \
                     "sll $13, $13, 16\n"                                                                              \
                     "or $12, $12, $13\n"                                                                              \
                     "mtc2 $12, $0\n"                                                                                  \
                     "lwc2 $1, 8(%0)"                                                                                  \
                     :                                                                                                 \
                     : "r"(v)                                                                                          \
                     : "$12", "$13")
#define gte_stclmv_r(m)                                                                                                \
    __asm__ volatile("mfc2 $12, $9\n"                                                                                  \
                     "mfc2 $13, $10\n"                                                                                 \
                     "mfc2 $14, $11\n"                                                                                 \
                     "sh $12, 0(%0)\n"                                                                                 \
                     "sh $13, 6(%0)\n"                                                                                 \
                     "sh $14, 12(%0)"                                                                                  \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_stlvl_r(v) __asm__ volatile("swc2 $9, 0(%0)\nswc2 $10, 4(%0)\nswc2 $11, 8(%0)" : : "r"(v) : "memory")
#define gte_ldrgb_r(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_nccs() __asm__ volatile("nop\nnop\n.word 0x4B08041B")
#define gte_strgb(reg, p) __asm__ volatile("swc2 $" #reg ", 0(%0)" : : "r"(p) : "memory")
#define gte_ldir0(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_ldmac(r, g, b) __asm__ volatile("mtc2 %0, $25\nmtc2 %1, $26\nmtc2 %2, $27" : : "r"(r), "r"(g), "r"(b))
#define gte_SetRotTrans(r)                                                                                             \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $0\n"                                                                                  \
                     "ctc2 $13, $1\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $2\n"                                                                                  \
                     "ctc2 $13, $3\n"                                                                                  \
                     "ctc2 $14, $4\n"                                                                                  \
                     "lw $12, 20(%0)\n"                                                                                \
                     "lw $13, 24(%0)\n"                                                                                \
                     "ctc2 $12, $5\n"                                                                                  \
                     "lw $14, 28(%0)\n"                                                                                \
                     "ctc2 $13, $6\n"                                                                                  \
                     "ctc2 $14, $7"                                                                                    \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_strgb2_r(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy_r(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsz_r(p) __asm__ volatile("swc2 $19, 0(%0)" : : "r"(p) : "memory")
#endif
#define COPY_ANIM(d, s)                                                                                                \
    {                                                                                                                  \
        ((int *)(d))[0] = ((int *)(s))[0];                                                                             \
        ((int *)(d))[1] = ((int *)(s))[1];                                                                             \
        ((int *)(d))[2] = ((int *)(s))[2];                                                                             \
        ((int *)(d))[3] = ((int *)(s))[3];                                                                             \
    }
#define MIRROR_V ((short *)0x1F8003F0)
/* r3 = r1 * r2 (libgte's CompMatrix, inline), each step straight from the pointers' registers. */
#define gte_CompMatrix_r(r1, r2, r3)                                                                                   \
    {                                                                                                                  \
        gte_SetRotMatrix_r(r1);                                                                                        \
        gte_ldclmv_r(r2);                                                                                              \
        gte_rtir();                                                                                                    \
        gte_stclmv_r(r3);                                                                                              \
        gte_ldclmv_r((char *)(r2) + 2);                                                                                \
        gte_rtir();                                                                                                    \
        gte_stclmv_r((char *)(r3) + 2);                                                                                \
        gte_ldclmv_r((char *)(r2) + 4);                                                                                \
        gte_rtir();                                                                                                    \
        gte_stclmv_r((char *)(r3) + 4);                                                                                \
        gte_SetTransMatrix_r(r1);                                                                                      \
        gte_ldlv0_r((r2)->t);                                                                              \
        gte_rt();                                                                                                      \
        gte_stlvl_r((r3)->t);                                                                              \
    }

/* A direction's sine and cosine (4.12). */
typedef struct SinCos {
    short sin, cos;
} SinCos;
typedef struct Short3 {
    short x, y, z;
} Short3;
/* A polygon's colours in a part's polygon list: a word, then RGB(pad) per corner. */
typedef struct PolyRGB {
    int x00;
    unsigned char c[4][4];
} PolyRGB;
/* A projected vertex in the scratchpad: its screen position and depth. */
typedef struct ProjVert {
    int sxy, sz;
} ProjVert;
/* The scratchpad as the pose code uses it: what to do, the two tables of the current animation (shorts each frame,
 * fixed shorts), and the root's and the bones' matrices. */
typedef struct PoseScratch {
    int flags; /* 1: translations from the animation; 2: place the root from the figure's position and angles */
    int pad04[2];
    short *frame_values;
    short *fixed_values;
    int pad14[3];
    MATRIX m[1]; /* the root, then each bone */
} PoseScratch;

/* A .BSX texture block's image (12 bytes): its place in VRAM and its pixels' offset from the block. */
typedef struct TexImage {
    short w, h, x, y;
    int offset;
} TexImage;

/* An effect slot (0x3C bytes, D_800C8100[]): the reflection keeps its plane in it. */
typedef union FieldFxSlot {
    struct {
        short normal_in[3]; /* as given */
        short dist;         /* along the normal */
        short normal[3];    /* unit (4.12) */
        short point[3];     /* the plane's point on an axis */
        short rot[3][3];    /* turns the plane's normal onto z */
    } plane;
    unsigned char bytes[0x3C];
} FieldFxSlot;
/* A vertex once turned (by the part's bone) and projected. */
typedef struct FieldVert {
    int sxy;
    unsigned int sz;
    short x, y, z, pad;
} FieldVert;

extern SinCos D_800C7538[256];   /* a direction's sine and cosine (4.12), 256 to a turn (D_800DF120) */
extern SVECTOR D_800C7938[];     /* the normals a colour's fourth byte picks, unit vectors at 4096 (D_800DF520) */
extern FieldVert *D_800C80BC;    /* the reflection's vertices (D_800E01FC) */
extern FieldFxSlot D_800C8100[]; /* the effect slots (D_800DFDFC.slots) */

/* end of declarations */

char *world_setup_figure_prims(Figure *m, char *work, int variant)
{
    unsigned int i;
    Part *parts;

    m->work = work;
    work += m->nbones * 32;
    parts = (Part *)(m->base + m->parts);
    for (i = 0; i < m->nparts; i++)
        work = world_setup_part_prims(&parts[i], work, 0, variant);
    world_scale_figure(m, m->scale, 0);
    return work;
}

/* Sets up a part's primitives in both buffers from its polygons: colours, texture coordinates, CLUT and texture page
 * (moved to texture variant `variant`), and the kinds; the vertices are filled each frame. */
char *world_setup_part_prims(Part *p, char *prims, int relocate, int variant)
{
    unsigned int buf;
    int du4, dv4, du8, dv8;
    unsigned int i, n;
    unsigned int *src;
    unsigned char *flags;
    char *out;
    int du, dv, dy;
    int *texinfo;
    unsigned short *uvs;

    texinfo = (int *)(p->base + p->texinfo);
    uvs = (unsigned short *)(p->base + p->uvs);

    if (relocate)
        p->base = (char *)p + 0x20;
    p->prims = prims;
    du4 = variant % 4 << 6;
    dv4 = variant / 4 << 5;
    du8 = variant % 8 << 5;
    dv8 = variant / 8 << 5;
    for (buf = 0; buf < 2; buf++) {
        out = prims;
        flags = (unsigned char *)(p->base + p->flags);
        if (buf)
            out += p->size;
        src = (unsigned int *)(p->base + p->polys);
        n = p->n_gt4;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT4), src += 6) {
            POLY_GT4 *poly = (POLY_GT4 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            *(unsigned int *)&poly->r3 = src[4];
            uv = src[5];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            *(unsigned short *)&poly->u3 = uvs[uv >> 24];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 12);
            poly->code = 0x3C;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            poly->u3 += du;
            poly->v3 += dv;
            if (flag & 0x10)
                poly->code = 0x3E;
        }
        n = p->n_gt3;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT3), src += 5) {
            POLY_GT3 *poly = (POLY_GT3 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            uv = src[4];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 9);
            poly->code = 0x34;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            if (flag & 0x10)
                poly->code = 0x36;
        }
        n = p->n_ft4;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT4), src += 3) {
            POLY_FT4 *poly = (POLY_FT4 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            uv = src[2];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            *(unsigned short *)&poly->u3 = uvs[uv >> 24];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 9);
            poly->code = 0x2C;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            poly->u3 += du;
            poly->v3 += dv;
            if (flag & 0x10)
                poly->code = 0x2E;
        }
        n = p->n_ft3;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT3), src += 3) {
            POLY_FT3 *poly = (POLY_FT3 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            uv = src[2];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 7);
            poly->code = 0x24;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            if (flag & 0x10)
                poly->code = 0x26;
        }
        n = p->n_f3;
        for (i = 0; i < n; i++, out += sizeof(POLY_F3), src += 2) {
            POLY_F3 *poly = (POLY_F3 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            setlen(poly, 4);
            poly->code = 0x20;
        }
        n = p->n_f4;
        for (i = 0; i < n; i++, out += sizeof(POLY_F4), src += 2) {
            POLY_F4 *poly = (POLY_F4 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            setlen(poly, 5);
            poly->code = 0x28;
        }
        n = p->n_g3;
        for (i = 0; i < n; i++, out += sizeof(POLY_G3), src += 4) {
            POLY_G3 *poly = (POLY_G3 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            setlen(poly, 6);
            poly->code = 0x30;
        }
        n = p->n_g4;
        for (i = 0; i < n; i++, out += sizeof(POLY_G4), src += 5) {
            POLY_G4 *poly = (POLY_G4 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            *(unsigned int *)&poly->r3 = src[4];
            setlen(poly, 8);
            poly->code = 0x38;
        }
    }
    return prims + p->size * 2;
}

void world_load_tex_images(char *block)
{
    RECT r;
    unsigned int i, n;
    TexImage *img;

    n = (unsigned char)block[4];
    img = (TexImage *)(block + 8);
    for (i = 0; i < n; i++) {
        r.x = img[i].x;
        r.y = img[i].y;
        r.w = img[i].w;
        r.h = img[i].h;
        func_80044000(&r, block + img[i].offset);
    }
}

#ifdef NON_MATCHING
/* Hand-written in the game (FIELD's and HIGHWAY's draw_figure, the same instructions): HIGHWAY's C with WORLD's globals. */
void world_draw_figure(Figure *m)
{
    MATRIX *scratch = (MATRIX *)0x1F800000;
    unsigned int w = *(unsigned int *)m;
    unsigned int pw, i;
    Part *part;
    MATRIX *root, *bone;

    if (!(w & 0xFF))
        return;
    part = (Part *)(m->parts + m->base);
    root = (MATRIX *)m->work;
    for (i = 0; i < w >> 24; i++, part++) {
        pw = *(unsigned int *)part;
        if (!(pw & 0xFF))
            continue;
        if ((signed char)(w >> 8) != -1) {
            /* The game reaches the bone as (pw & 0xFFFF) >> 3 here but (pw & 0xFF00) >> 3 below. */
            bone = (MATRIX *)((char *)root + ((pw & 0xFFFF) >> 3));
            gte_CompMatrix(root, bone, scratch);
            gte_SetRotMatrix_r(scratch);
            gte_SetTransMatrix_r(scratch);
        } else {
            bone = (MATRIX *)((char *)root + ((pw & 0xFF00) >> 3));
            gte_SetRotMatrix_r(bone);
            gte_SetTransMatrix_r(bone);
        }
        world_project_part(part);
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_draw_figure);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game, as HIGHWAY's highway_project_part: its C with WORLD's globals. */

#ifdef NATIVE
#define gte_ldv3c(v)                                                                                                   \
    (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]),                                   \
     gte_write(2, ((unsigned int *)(v))[2]), gte_write(3, ((unsigned int *)(v))[3]),                                   \
     gte_write(4, ((unsigned int *)(v))[4]), gte_write(5, ((unsigned int *)(v))[5]))
#define gte_lwc2_m(reg, x) gte_write(reg, (x))
#define gte_op_now(cmd) gte_cmd((cmd) & 0x1FFFFFF)
#define gte_rtpt() gte_cmd(0x280030)
#define gte_st1(p) (((int *)(p))[0] = gte_read(14), ((int *)(p))[1] = gte_read(19))
#define gte_st3(p)                                                                                                     \
    (((int *)(p))[0] = gte_read(12), ((int *)(p))[2] = gte_read(13), ((int *)(p))[4] = gte_read(14),                   \
     ((int *)(p))[1] = gte_read(17), ((int *)(p))[3] = gte_read(18), ((int *)(p))[5] = gte_read(19))
#else
#define gte_ldv3c(v)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 8(%0)\nlwc2 $3, 12(%0)\nlwc2 $4, 16(%0)\n"              \
                     "lwc2 $5, 20(%0)"                                                                                 \
                     :                                                                                                 \
                     : "r"(v))
#define gte_lwc2_m(reg, x) __asm__ volatile("lwc2 $" #reg ", %0" : : "m"(x))
#define gte_op_now(cmd) __asm__ volatile(".word " #cmd)
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_st1(p) __asm__ volatile("swc2 $14, 0(%0)\nswc2 $19, 4(%0)" : : "r"(p) : "memory")
#define gte_st3(p)                                                                                                     \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 8(%0)\nswc2 $14, 16(%0)\nswc2 $17, 4(%0)\nswc2 $18, 12(%0)\n"         \
                     "swc2 $19, 20(%0)"                                                                                \
                     :                                                                                                 \
                     : "r"(p)                                                                                          \
                     : "memory")
#endif
#define QUADS(T, step)                                                                                                 \
    for (i = 0; i < count; prim += sizeof(T)) {                                                                        \
        T *poly = (T *)prim;                                                                                           \
                                                                                                                       \
        w = *src;                                                                                                      \
        a = &pv[w & 0xFF];                                                                                             \
        b = &pv[(w & 0xFF00) >> 8];                                                                                    \
        c = &pv[w >> 16 & 0xFF];                                                                                       \
        d = &pv[w >> 24];                                                                                              \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        gte_mtc2(12, xa);                                                                                              \
        gte_mtc2(14, xc);                                                                                              \
        gte_mtc2(13, xb);                                                                                              \
        i++;                                                                                                           \
        src += step;                                                                                                   \
        gte_op_now(0x4B400006);                                                                                        \
        tag = *(unsigned int *)poly;                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        if (gte_mfc2_nop(24) <= 0) {                                                                                   \
            *(unsigned int *)poly = tag & hi;                                                                          \
        } else {                                                                                                       \
            *(int *)&poly->x3 = d->sxy;                                                                                \
            e = &ot[(a->sz + b->sz + c->sz + d->sz) / 16];                                                             \
            link = *e;                                                                                                 \
            *(unsigned int *)poly = (tag & hi) | (link & lo);                                                          \
            *e = (link & hi) | ((unsigned int)poly & lo);                                                              \
        }                                                                                                              \
    }
#define TRIS(T, step)                                                                                                  \
    for (i = 0; i < count; prim += sizeof(T)) {                                                                        \
        T *poly = (T *)prim;                                                                                           \
                                                                                                                       \
        w = *src;                                                                                                      \
        a = &pv[w & 0xFF];                                                                                             \
        b = &pv[(w & 0xFF00) >> 8];                                                                                    \
        c = &pv[w >> 16 & 0xFF];                                                                                       \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        gte_mtc2(12, xa);                                                                                              \
        gte_mtc2(14, xc);                                                                                              \
        gte_mtc2(13, xb);                                                                                              \
        i++;                                                                                                           \
        src += step;                                                                                                   \
        gte_op_now(0x4B400006);                                                                                        \
        tag = *(unsigned int *)poly;                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        if (gte_mfc2_nop(24) <= 0) {                                                                                   \
            *(unsigned int *)poly = tag & hi;                                                                          \
        } else {                                                                                                       \
            gte_lwc2_m(17, a->sz);                                                                                     \
            gte_lwc2_m(18, b->sz);                                                                                     \
            gte_lwc2_m(19, c->sz);                                                                                     \
            gte_op_now(0x4B58002D);                                                                                    \
            e = &ot[gte_mfc2_nop(7)];                                                                                  \
            link = *e;                                                                                                 \
            *(unsigned int *)poly = (tag & hi) | (link & lo);                                                          \
            *e = (link & hi) | ((unsigned int)poly & lo);                                                              \
        }                                                                                                              \
    }
void world_project_part(Part *p)
{
    ProjVert *pv = (ProjVert *)0x1F800008;
    ProjVert *out = (ProjVert *)0x1F800008;
    unsigned int *ot = D_800C7530;
    unsigned int hi = 0xFF000000, lo = 0xFFFFFF;
    unsigned int i, n, count, counts, w, tag, link, *e;
    int xa, xb, xc;
    unsigned int *src;
    char *prim;
    ProjVert *a, *b, *c, *d;

    n = p->nverts;
    count = p->nverts / 3;
    src = (unsigned int *)(p->base + 4);
    for (i = 0; i < count; i++, src += 6, out += 3) {
        gte_ldv3c(src);
        gte_rtpt();
        gte_st3(out);
    }
    for (i = count * 3; i < n; i++, src += 2, out++) {
        gte_ldv0_r(src);
        gte_rtps();
        gte_st1(out);
    }
    prim = p->prims;
    if (D_800C752C[0])
        prim += p->size;
    counts = *(unsigned int *)&p->n_gt4;
    count = counts & 0xFF;
    QUADS(POLY_GT4, 6)
    count = (counts & 0xFF00) >> 8;
    TRIS(POLY_GT3, 5)
    count = counts >> 16 & 0xFF;
    QUADS(POLY_FT4, 3)
    count = counts >> 24;
    TRIS(POLY_FT3, 3)
    counts = *(unsigned int *)&p->n_f3;
    count = counts & 0xFF;
    TRIS(POLY_F3, 2)
    count = (counts & 0xFF00) >> 8;
    QUADS(POLY_F4, 2)
    count = counts >> 16 & 0xFF;
    TRIS(POLY_G3, 4)
    count = counts >> 24;
    QUADS(POLY_G4, 5)
}
#undef QUADS
#undef TRIS
#undef gte_ldv3c
#undef gte_lwc2_m
#undef gte_op_now
#undef gte_rtpt
#undef gte_st1
#undef gte_st3
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_project_part);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game, as HIGHWAY's highway_pose_figure: its C with WORLD's globals. */

#ifdef NATIVE
#define gte_mfc2(reg) ((int)gte_read(reg))
#else
#define gte_mfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg : "=r"(_v));                                                                \
        _v;                                                                                                            \
    })
#endif
#define gte_gpf0() gte_op(0x4B90003D)
#define gte_gpf12() gte_op(0x4B98003D)
#define gte_mac12_rtir()                                                                                               \
    {                                                                                                                  \
        gte_mtc2(9, gte_mfc2(25) >> 12 & 0xFFFF);                                                                      \
        gte_mtc2(10, gte_mfc2(26) >> 12 & 0xFFFF);                                                                     \
        gte_mtc2(11, gte_mfc2(27) >> 12 & 0xFFFF);                                                                     \
        gte_rtir();                                                                                                    \
    }
void world_pose_figure(Figure *m, MATRIX *root, int anim, int frame)
{
    PoseScratch *sp = (PoseScratch *)0x1F800000;
    MATRIX *w;
    MATRIX *out;
    MATRIX *parent;
    Anim *q;
    unsigned char *frame_angles;
    unsigned int *rec;
    unsigned int sa, sb, sc, ha, hb, hc, word, bone, extra, i0, i1;
    int c0, c1, c2, a, b, c;
    int i, n, count;

    if (!m->on)
        return;
    gte_SetRotMatrix_r(root);
    gte_SetTransMatrix_r(root);
    w = &sp->m[0];
    if (sp->flags & 2) {
        /* The root: the figure's position (a VECTOR at 0x08) through root, and its angles (bytes 1-3 of the word at
         * 0x04) turned by root's rotation, one column at a time. */
        gte_ldlv0((char *)m + 8);
        gte_rt();
        word = *(unsigned int *)((char *)m + 4);
        gte_stlvl(&w->t);
        sa = *(unsigned int *)&D_800C7538[word >> 8 & 0xFF];
        sb = *(unsigned int *)&D_800C7538[word >> 16 & 0xFF];
        sc = *(unsigned int *)&D_800C7538[word >> 24];
        ha = sa >> 16;
        hb = sb >> 16;
        hc = sc >> 16;
        gte_mtc2(8, -((int)sa >> 16));
        gte_mtc2(9, sb & 0xFFFF);
        gte_mtc2(10, hb & 0xFFFF);
        gte_gpf12();
        gte_mtc2(9, gte_mfc2(25) & 0xFFFF);
        gte_mtc2(10, sa & 0xFFFF);
        gte_mtc2(11, gte_mfc2(26) & 0xFFFF);
        gte_rtir();
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, sa);
        gte_mtc2(9, sb);
        gte_mtc2(10, hb);
        w->m[0][1] = c0;
        w->m[1][1] = c1;
        gte_gpf12();
        w->m[2][1] = c2;
        a = gte_mfc2(25) & 0xFFFF;
        b = gte_mfc2(26) & 0xFFFF;
        gte_mtc2(8, sc);
        gte_mtc2(9, a);
        gte_mtc2(10, ha);
        gte_mtc2(11, b);
        c = -sb;
        gte_gpf0();
        gte_mtc2(8, hc);
        gte_mtc2(9, hb);
        gte_mtc2(10, 0);
        gte_mtc2(11, c & 0xFFFF);
        gte_gpl0();
        gte_mac12_rtir()
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, hc);
        gte_mtc2(9, a);
        gte_mtc2(10, ha);
        gte_mtc2(11, b);
        w->m[0][0] = c0;
        w->m[1][0] = c1;
        gte_gpf0();
        w->m[2][0] = c2;
        gte_mtc2(8, -(short)sc);
        gte_mtc2(9, hb);
        gte_mtc2(10, 0);
        gte_mtc2(11, c & 0xFFFF);
        gte_gpl0();
        gte_mac12_rtir()
        w->m[0][2] = gte_mfc2(9);
        w->m[1][2] = gte_mfc2(10);
        w->m[2][2] = gte_mfc2(11);
    } else
        *w = *root;
    q = (Anim *)(m->anims + m->base) + anim;
    sp->frame_values = (short *)(q->ofs_a + q->base) + frame;
    sp->fixed_values = (short *)(q->ofs_b + q->base);
    frame_angles = (unsigned char *)(*(unsigned short *)&q->x0A + q->base) + frame;
    n = m->nbones;
    count = q->nframes;
    rec = (unsigned int *)(q->base + 4);
    for (i = 0; i < n; i++, rec += 2) {
        /* A bone's word: its length, its parent (-1: the root) and whether it is drawn (its matrix kept). */
        bone = ((unsigned int *)m->base)[i];
        out = &sp->m[i + 1];
        parent = &sp->m[(signed char)(bone >> 16) + 1];
        w = (int)bone >> 24 ? (MATRIX *)(m->work + i * 32) : 0;
        out->t[2] = (short)bone;
        gte_SetRotMatrix_r(parent);
        gte_SetTransMatrix_r(parent);
        /* Its record: three angles, each fixed or (bits 0-2) an index into the frame's angle bytes. */
        word = rec[0];
        a = word >> 8 & 0xFF;
        b = word >> 16 & 0xFF;
        c = word >> 24;
        gte_mtc2(8, count);
        gte_mtc2(9, a);
        gte_mtc2(10, b);
        gte_mtc2(11, c);
        gte_gpf0();
        if (word & 1)
            a = frame_angles[gte_mfc2(25)];
        if (word & 2)
            b = frame_angles[gte_mfc2(26)];
        if (word & 4)
            c = frame_angles[gte_mfc2(27)];
        sa = *(unsigned int *)&D_800C7538[a];
        sb = *(unsigned int *)&D_800C7538[b];
        sc = *(unsigned int *)&D_800C7538[c];
        ha = sa >> 16;
        hb = sb >> 16;
        hc = sc >> 16;
        gte_mtc2(8, ha);
        gte_mtc2(9, sb & 0xFFFF);
        gte_mtc2(10, hb);
        gte_gpf12();
        gte_mtc2(9, gte_mfc2(25) & 0xFFFF);
        gte_mtc2(10, -sa & 0xFFFF);
        gte_mtc2(11, gte_mfc2(26) & 0xFFFF);
        gte_rtir();
        out->t[0] = 0;
        out->t[1] = 0;
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, sa);
        gte_mtc2(9, sb & 0xFFFF);
        gte_mtc2(10, hb);
        out->m[0][2] = c0;
        out->m[1][2] = c1;
        gte_gpf12();
        out->m[2][2] = c2;
        if (w)
            w->m[0][2] = c0;
        i0 = gte_mfc2(25) & 0xFFFF;
        i1 = gte_mfc2(26) & 0xFFFF;
        gte_mtc2(8, sc);
        gte_mtc2(9, i0);
        gte_mtc2(10, ha);
        gte_mtc2(11, i1);
        gte_gpf0();
        if (w)
            w->m[1][2] = c1;
        gte_mtc2(8, hc);
        gte_mtc2(9, hb);
        gte_mtc2(10, 0);
        gte_mtc2(11, -sb & 0xFFFF);
        gte_gpl0();
        if (w)
            w->m[2][2] = c2;
        gte_mac12_rtir()
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, hc);
        gte_mtc2(9, i0);
        gte_mtc2(10, ha);
        gte_mtc2(11, i1);
        out->m[0][0] = c0;
        out->m[1][0] = c1;
        gte_gpf0();
        out->m[2][0] = c2;
        if (w)
            w->m[0][0] = c0;
        gte_mtc2(8, sc);
        gte_mtc2(9, -(short)hb & 0xFFFF);
        gte_mtc2(10, 0);
        gte_mtc2(11, sb & 0xFFFF);
        gte_gpl0();
        if (w)
            w->m[1][0] = c1;
        gte_mac12_rtir()
        if (w)
            w->m[2][0] = c2;
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        /* Its offsets: each from the frame's values (bits 4-6), the fixed ones, or (0xFF) none; z adds to the
         * length, x and y replace. */
        if (sp->flags & 1) {
            gte_mtc2(8, count);
            extra = rec[1];
            if (word & 0x40) {
                gte_mtc2(9, (extra & 0xFF0000) >> 16);
                gte_gpf0();
                out->t[2] += sp->frame_values[gte_mfc2(25)];
            } else if ((extra & 0xFF0000) != 0xFF0000)
                out->t[2] += sp->fixed_values[(extra & 0xFF0000) >> 16];
            if (word & 0x10) {
                gte_mtc2(9, extra & 0xFF);
                gte_gpf0();
                out->t[0] = sp->frame_values[gte_mfc2(25)];
            } else if ((extra & 0xFF) != 0xFF)
                out->t[0] = sp->fixed_values[extra & 0xFF];
            if (word & 0x20) {
                gte_mtc2(9, (extra & 0xFF00) >> 8);
                gte_gpf0();
                out->t[1] = sp->frame_values[gte_mfc2(25)];
            } else if ((extra & 0xFF00) != 0xFF00)
                out->t[1] = sp->fixed_values[(extra & 0xFF00) >> 8];
        }
        /* The place: the offsets through the parent's matrix. */
        gte_ldlv0(&out->t);
        out->m[0][1] = c0;
        out->m[1][1] = c1;
        gte_rt();
        out->m[2][1] = c2;
        if (w) {
            w->m[0][1] = c0;
            w->m[1][1] = c1;
            w->m[2][1] = c2;
        }
        gte_stlvl(&out->t);
        if (w)
            gte_stlvl(&w->t);
    }
}
#undef gte_gpf0
#undef gte_gpf12
#undef gte_mac12_rtir
#undef gte_mfc2
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_pose_figure);
#endif

/* Scales a whole figure by scale (0x1000 is 1): its parts' vertices, its bones' lengths and its animations. */
void world_scale_figure(Figure *m, short scale, int force)
{
    MATRIX *mat = (MATRIX *)0x1F800000;
    SVECTOR *in = (SVECTOR *)0x1F800020;
    VECTOR *out = (VECTOR *)0x1F800028;
    unsigned int i;
    unsigned int n;
    Part *parts;
    Anim *pieces;
    short *len;

    n = m->nparts;
    parts = (Part *)(m->parts + m->base);
    for (i = 0; i < n; i++)
        world_scale_part(&parts[i], scale, force);
    mat->m[0][0] = scale;
    mat->m[1][1] = scale;
    mat->m[2][2] = scale;
    mat->t[0] = mat->t[1] = mat->t[2] = 0;
    mat->m[0][1] = mat->m[0][2] = mat->m[1][0] = mat->m[1][2] = mat->m[2][0] = mat->m[2][1] = 0;
    gte_SetRotMatrix_r(mat);
    gte_SetTransMatrix_r(mat);
    /* The lengths are ints; their low halves are turned three at a time, the rest one by one. */
    n = m->nbones / 3;
    len = (short *)m->base;
    for (i = 0; i < n; i++) {
        in->vx = len[i * 6];
        in->vy = len[i * 6 + 2];
        in->vz = len[i * 6 + 4];
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        len[i * 6] = out->vx;
        len[i * 6 + 2] = out->vy;
        len[i * 6 + 4] = out->vz;
    }
    for (i = n * 3; i < m->nbones; i++) {
        in->vx = len[i * 2];
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        len[i * 2] = out->vx;
    }
    n = m->nanims;
    pieces = (Anim *)(m->anims + m->base);
    for (i = 0; i < n; i++)
        world_scale_anim(&pieces[i], scale, force);
}

/* Scales a part's vertices by scale (0x1000 is 1), once: the flag word before them says it is done, unless forced. */
void world_scale_part(Part *p, short scale, int force)
{
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *out = (VECTOR *)0x1F800020;
    SVECTOR *v;
    unsigned int i, n;

    if ((*(int *)p->base & 1) && !force)
        return;
    m->m[0][0] = scale;
    m->m[1][1] = scale;
    m->m[2][2] = scale;
    m->t[0] = m->t[1] = m->t[2] = 0;
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0;
    gte_SetRotMatrix_r(m);
    gte_SetTransMatrix_r(m);
    n = p->nverts;
    v = (SVECTOR *)(p->base + 4);
    for (i = 0; i < n; i++) {
        gte_ldv0_r(&v[i]);
        gte_rt();
        gte_stlvnl_r(out);
        v[i].vx = out->vx;
        v[i].vy = out->vy;
        v[i].vz = out->vz;
    }
    *(int *)p->base |= 1;
}

#ifdef NON_MATCHING
/* NON_MATCHING: register choice only (the outer counter and the group pointer, the second section's counter and
 * offset swap), as FIELD's, HIGHWAY's and CHOCOBO's twins. */
/* Scales an animation's coordinates (shorts, by threes where they can) by scale (0x1000 is 1), once: the flag word
 * before them says it is done, unless forced. */
void world_scale_anim(Anim *q, short scale, int force)
{
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *in = (SVECTOR *)0x1F800000;
    VECTOR *out = (VECTOR *)0x1F800008;
    unsigned int g, i, n, n3, count;
    Short3 *v;
    short *s;

    if (*(int *)q->base && !force)
        return;
    m->m[0][0] = scale;
    m->m[1][1] = scale;
    m->m[2][2] = scale;
    m->t[0] = m->t[1] = m->t[2] = 0;
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0;
    gte_SetRotMatrix_r(m);
    gte_SetTransMatrix_r(m);
    n = q->groups;
    count = q->nframes;
    for (g = 0; g < n; g++) {
        s = (short *)(q->base + q->ofs_a) + g * count;
        v = (Short3 *)s;
        n3 = count / 3;
        for (i = 0; i < n3; i++) {
            in->vx = v[i].x;
            in->vy = v[i].y;
            in->vz = v[i].z;
            gte_ldv0_r(in);
            gte_rt();
            gte_stlvnl_r(out);
            v[i].x = out->vx;
            v[i].y = out->vy;
            v[i].z = out->vz;
        }
        for (i = n3 * 3; i < count; i++) {
            in->vx = s[i];
            gte_ldv0_r(in);
            gte_rt();
            gte_stlvnl_r(out);
            s[i] = out->vx;
        }
    }
    n = q->n_b;
    n3 = n / 3;
    for (i = 0; i < n3; i++) {
        v = (Short3 *)(q->base + q->ofs_b);
        in->vx = v[i].x;
        in->vy = v[i].y;
        in->vz = v[i].z;
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        v[i].x = out->vx;
        v[i].y = out->vy;
        v[i].z = out->vz;
    }
    for (i = n3 * 3; i < n; i++) {
        s = (short *)(q->base + q->ofs_b);
        in->vx = s[i];
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        s[i] = out->vx;
    }
    *(int *)q->base = 1;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_scale_anim);
#endif

/* Tints every part of a model by the RGB offset in b (x, y, z as little-endian shorts, then whether to tint every
 * primitive or only the linked ones). */
int world_tint_figure(Figure *m, unsigned char *b)
{
#ifndef NATIVE
    SVECTOR unused; /* never used, but the game keeps its stack room */
#endif
    unsigned int i;
    unsigned int n = m->nparts;
    Part *parts = (Part *)(m->base + m->parts);
    short x = b[1] << 8 | b[0], y = b[3] << 8 | b[2], z = b[5] << 8 | b[4];

    *(int *)0x1F800200 = b[6];
    for (i = 0; i < n; i++)
        world_tint_part(&parts[i], x, y, z);
    return 1;
}

/* Tints a part's primitives in the buffer being drawn: each corner's colour from its polygon plus (x, y, z) (an RGB
 * offset), keeping the primitives' kinds. With bit 0 of the scratchpad flag clear, only linked primitives. */
#ifdef NATIVE
#define gte_ldir_rgb(p)                                                                                                \
    (gte_write(9, ((unsigned char *)(p))[0]), gte_write(10, ((unsigned char *)(p))[1]),                                \
     gte_write(11, ((unsigned char *)(p))[2]))
#else
#define gte_ldir_rgb(p)                                                                                                \
    __asm__ volatile("lbu $12, 0(%0)\nlbu $13, 1(%0)\nlbu $14, 2(%0)\nmtc2 $12, $9\nmtc2 $13, $10\nmtc2 $14, $11"      \
                     :                                                                                                 \
                     : "r"(p)                                                                                          \
                     : "$12", "$13", "$14")
#endif
#define TINT(c)                                                                                                        \
    {                                                                                                                  \
        gte_ldmac(r, g, b);                                                                                            \
        gte_ldir_rgb(c);                                                                                               \
        gte_gpl0();                                                                                                    \
    }
void world_tint_part(Part *p, short x, short y, short z)
{
    char *out = p->prims;
    PolyRGB *src = (PolyRGB *)(p->base + p->polys);
    int r, g, b;
    unsigned int i, n, counts;
    unsigned char code;

    if (D_800C752C[0])
        out += p->size;
    gte_ldir0(16);
    r = x << 4;
    g = y << 4;
    b = z << 4;
    if (*(int *)0x1F800200 & 1) {
        counts = *(unsigned int *)&p->n_gt4;
        n = counts & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT4), src = (PolyRGB *)((char *)src + 0x18)) {
            POLY_GT4 *poly = (POLY_GT4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            TINT(src->c[3]);
            gte_strgb(22, &poly->r3);
            poly->code = code;
        }
        n = (counts & 0xFF00) >> 8;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT3), src = (PolyRGB *)((char *)src + 0x14)) {
            POLY_GT3 *poly = (POLY_GT3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            poly->code = code;
        }
        n = counts >> 16 & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT4), src = (PolyRGB *)((char *)src + 0xC)) {
            POLY_FT4 *poly = (POLY_FT4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        n = counts >> 24;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT3), src = (PolyRGB *)((char *)src + 0xC)) {
            POLY_FT3 *poly = (POLY_FT3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        counts = *(unsigned int *)&p->n_f3;
        n = counts & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_F3), src = (PolyRGB *)((char *)src + 8)) {
            POLY_F3 *poly = (POLY_F3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        n = (counts & 0xFF00) >> 8;
        for (i = 0; i < n; i++, out += sizeof(POLY_F4), src = (PolyRGB *)((char *)src + 8)) {
            POLY_F4 *poly = (POLY_F4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        n = counts >> 16 & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_G3), src = (PolyRGB *)((char *)src + 0x10)) {
            POLY_G3 *poly = (POLY_G3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            poly->code = code;
        }
        n = counts >> 24;
        for (i = 0; i < n; i++, out += sizeof(POLY_G4), src = (PolyRGB *)((char *)src + 0x14)) {
            POLY_G4 *poly = (POLY_G4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            TINT(src->c[3]);
            gte_strgb(22, &poly->r3);
            poly->code = code;
        }
        return;
    }
    /* Only the primitives linked into an ordering table this frame (a tag's address is 0 otherwise). */
    counts = *(unsigned int *)&p->n_gt4;
    n = counts & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_GT4), src = (PolyRGB *)((char *)src + 0x18)) {
        POLY_GT4 *poly = (POLY_GT4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        TINT(src->c[3]);
        gte_strgb(22, &poly->r3);
        poly->code = code;
    }
    n = (counts & 0xFF00) >> 8;
    for (i = 0; i < n; i++, out += sizeof(POLY_GT3), src = (PolyRGB *)((char *)src + 0x14)) {
        POLY_GT3 *poly = (POLY_GT3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        poly->code = code;
    }
    n = counts >> 16 & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_FT4), src = (PolyRGB *)((char *)src + 0xC)) {
        POLY_FT4 *poly = (POLY_FT4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    n = counts >> 24;
    for (i = 0; i < n; i++, out += sizeof(POLY_FT3), src = (PolyRGB *)((char *)src + 0xC)) {
        POLY_FT3 *poly = (POLY_FT3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    counts = *(unsigned int *)&p->n_f3;
    n = counts & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_F3), src = (PolyRGB *)((char *)src + 8)) {
        POLY_F3 *poly = (POLY_F3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    n = (counts & 0xFF00) >> 8;
    for (i = 0; i < n; i++, out += sizeof(POLY_F4), src = (PolyRGB *)((char *)src + 8)) {
        POLY_F4 *poly = (POLY_F4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    n = counts >> 16 & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_G3), src = (PolyRGB *)((char *)src + 0x10)) {
        POLY_G3 *poly = (POLY_G3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        poly->code = code;
    }
    n = counts >> 24;
    for (i = 0; i < n; i++, out += sizeof(POLY_G4), src = (PolyRGB *)((char *)src + 0x14)) {
        POLY_G4 *poly = (POLY_G4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        TINT(src->c[3]);
        gte_strgb(22, &poly->r3);
        poly->code = code;
    }
}
#undef TINT
#undef gte_ldir_rgb

#ifdef NON_MATCHING
/* NON_MATCHING: register choice: the game rematerialises every scratchpad constant into a3, GCC keeps some in t0/a2
 * (as FIELD's twin). */
/* Lights a model's polygon colours in place once (b: the back colour, the light colours by column, the light
 * directions, then whether to light them again), each visible part with the lights turned into its bone's space (and
 * by the root's turn when the model has one). */
int world_bake_figure_light(Figure *m, unsigned char *b)
{
    MATRIX light;
    MATRIX *color;
#ifndef NATIVE
    SVECTOR unused[7]; /* never used, but the game keeps its stack room */
#endif
    MATRIX *lm, *lm2;
    int force;
    MATRIX *bones = (MATRIX *)m->work;
    Part *parts = (Part *)(m->parts + m->base);
    unsigned int i;

    gte_SetBackColor(b[0], b[1], b[2]);
    color = (MATRIX *)0x1F800200;
    color->m[0][0] = b[3] << 4;
    color->m[1][0] = b[4] << 4;
    color->m[2][0] = b[5] << 4;
    color->m[0][1] = b[6] << 4;
    color->m[1][1] = b[7] << 4;
    color->m[2][1] = b[8] << 4;
    color->m[0][2] = b[9] << 4;
    color->m[1][2] = b[10] << 4;
    color->m[2][2] = b[11] << 4;
    color->t[0] = color->t[1] = color->t[2] = 0;
    gte_SetColorMatrix_r(color);
    light.m[0][0] = b[12] | b[13] << 8;
    light.m[0][1] = b[14] | b[15] << 8;
    light.m[0][2] = b[16] | b[17] << 8;
    light.m[1][0] = b[18] | b[19] << 8;
    light.m[1][1] = b[20] | b[21] << 8;
    light.m[1][2] = b[22] | b[23] << 8;
    light.m[2][0] = b[24] | b[25] << 8;
    light.m[2][1] = b[26] | b[27] << 8;
    light.m[2][2] = b[29] << 8 | b[28];
    light.t[0] = light.t[1] = light.t[2] = 0;
    force = b[30];
    for (i = 0; i < m->nparts; i++) {
        if (parts[i].visible) {
            lm = (MATRIX *)0x1F800220;
            if (m->x01 != -1) {
                lm2 = (MATRIX *)0x1F800240;
                gte_CompMatrix_r(bones, &bones[parts[i].bone], lm);
                gte_CompMatrix_r(&light, lm, lm2);
                gte_SetLightMatrix_r(lm2);
            } else {
                gte_CompMatrix_r(&light, &bones[parts[i].bone], lm);
                gte_SetLightMatrix_r(lm);
            }
        }
        world_bake_part_light(&parts[i], force);
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_bake_figure_light);
#endif

/* Lights a part's polygon colours in place with nccs (the light, colour and back colour matrices set), once: bit 1
 * of the flag word before its vertices says it is done, unless forced. */
#define BAKE(c, s)                                                                                                     \
    {                                                                                                                  \
        gte_ldv0_r(&normals[(c)[3]]);                                                                                  \
        gte_ldrgb_r(s);                                                                                                \
        gte_nccs();                                                                                                    \
        gte_strgb(22, lit);                                                                                            \
        (c)[0] = lit[0];                                                                                               \
        (c)[1] = lit[1];                                                                                               \
        (c)[2] = lit[2];                                                                                               \
    }
#define BAKE_1(step)                                                                                                   \
    for (i = 0; i < n; i++, src = (PolyRGB *)((char *)src + step))                                                     \
        BAKE(src->c[0], src->c[0])
#define BAKE_N(step, corners)                                                                                          \
    for (i = 0; i < n; i++, src = (PolyRGB *)((char *)src + step)) {                                                   \
        PolyRGB *s = src;                                                                                                   \
        for (j = 0; j < corners; j++)                                                                                  \
            BAKE(src->c[j], s->c[j])                                                                                   \
    }
void world_bake_part_light(Part *p, int force)
{
    SVECTOR *normals = D_800C7938;
    unsigned char *lit = (unsigned char *)0x1F800000;
    PolyRGB *src;
    unsigned int i, j, n, counts;

    if ((*(int *)p->base & 2) && !force)
        return;
    src = (PolyRGB *)(p->base + p->polys);
    counts = *(unsigned int *)&p->n_gt4;
    n = counts & 0xFF;
    BAKE_N(0x18, 4)
    n = (counts & 0xFF00) >> 8;
    BAKE_N(0x14, 3)
    n = counts >> 16 & 0xFF;
    BAKE_1(0xC)
    n = counts >> 24;
    BAKE_1(0xC)
    counts = *(unsigned int *)&p->n_f3;
    n = counts & 0xFF;
    BAKE_1(8)
    n = (counts & 0xFF00) >> 8;
    BAKE_1(8)
    n = counts >> 16 & 0xFF;
    BAKE_N(0x10, 3)
    n = counts >> 24;
    BAKE_N(0x14, 4)
    *(int *)p->base |= 2;
}
#undef BAKE
#undef BAKE_1
#undef BAKE_N

/* Turns semi-transparency and plain texturing (no shading) on or off for every primitive of a part, in both buffers
 * (FIELD's field_set_figure_semitrans takes the figure; the world map loops over the parts itself). */
#define SEMI_SHADE(T)                                                                                                  \
    for (j = 0; j < n; j++, prim += sizeof(T)) {                                                                       \
        if (on)                                                                                                        \
            ((T *)prim)->code |= 2;                                                                                    \
        else                                                                                                           \
            ((T *)prim)->code &= ~2;                                                                                   \
        if (on)                                                                                                        \
            ((T *)prim)->code |= 1;                                                                                    \
        else                                                                                                           \
            ((T *)prim)->code &= ~1;                                                                                   \
    }
void world_set_part_semitrans(Part *part, int on)
{
    unsigned int buf, j, n;
    char *prim;

    for (buf = 0; buf < 2; buf++) {
        prim = part->prims;
        if (buf)
            prim += part->size;
        n = part->n_gt4;
        SEMI_SHADE(POLY_GT4)
        n = part->n_gt3;
        SEMI_SHADE(POLY_GT3)
        n = part->n_ft4;
        SEMI_SHADE(POLY_FT4)
        n = part->n_ft3;
        SEMI_SHADE(POLY_FT3)
        n = part->n_f3;
        SEMI_SHADE(POLY_F3)
        n = part->n_f4;
        SEMI_SHADE(POLY_F4)
        n = part->n_g3;
        SEMI_SHADE(POLY_G3)
        n = part->n_g4;
        SEMI_SHADE(POLY_G4)
    }
}
#undef SEMI_SHADE

#ifdef NON_MATCHING
/* NON_MATCHING: stack placement (the game spills model at sp+0x10 with free slots behind it) and two register picks
 * (as FIELD's twin). */
int world_fx_reflect(Figure *model, unsigned char *cmd)
{
#ifndef NATIVE
    VECTOR unused; /* the game's frame keeps room nothing uses */
#endif
    FieldFxSlot *s = &D_800C8100[cmd[1]];
    Part *parts;
    SVECTOR *n, *pt, *up, *cross, *axis;
    MATRIX *to, *rot, *back, *part, *undo;
    MATRIX *mats;
    short *v;
    short cs, sn;
    int ax, ay, az;
    int xx, yy, zz, xy, xz, yz, xs, ys, zs;
    int c1;
    unsigned int i;
    unsigned int k;

    switch (cmd[0]) {
    case 0:
        n = (SVECTOR *)0x1F800208;
        pt = (SVECTOR *)0x1F800210;
        up = (SVECTOR *)0x1F800218;
        s->plane.normal_in[0] = cmd[2] | cmd[3] << 8;
        s->plane.normal_in[1] = cmd[4] | cmd[5] << 8;
        s->plane.normal_in[2] = cmd[6] | cmd[7] << 8;
        s->plane.dist = cmd[8] | cmd[9] << 8;
        ((SVECTOR *)0x1F800200)->vx = s->plane.normal_in[0];
        ((SVECTOR *)0x1F800200)->vy = s->plane.normal_in[1];
        ((SVECTOR *)0x1F800200)->vz = s->plane.normal_in[2];
        ((SVECTOR *)0x1F800200)->pad = 0;
        VectorNormalSS((SVECTOR *)0x1F800200, n);
        cross = (SVECTOR *)0x1F800220;
        s->plane.normal[0] = n->vx;
        s->plane.normal[1] = n->vy;
        axis = (SVECTOR *)0x1F800228;
        s->plane.normal[2] = n->vz;
        /* the point where the plane meets the first axis the normal isn't flat on */
        if (n->vz) {
            pt->vy = 0;
            pt->vx = 0;
            pt->vz = (s->plane.dist << 12) / n->vz;
        } else if (n->vy) {
            pt->vz = 0;
            pt->vx = 0;
            pt->vy = (s->plane.dist << 12) / n->vy;
        } else if (n->vx) {
            pt->vz = 0;
            pt->vy = 0;
            pt->vx = (s->plane.dist << 12) / n->vx;
        } else {
            return 1;
        }
        s->plane.point[0] = pt->vx;
        s->plane.point[1] = pt->vy;
        s->plane.point[2] = pt->vz;
        /* the turn taking the normal onto z: its cosine and sine, and the axis it turns about */
        up->vx = 0;
        up->vy = 0;
        up->vz = 0x1000;
        cs = (n->vx * up->vx + n->vy * up->vy + n->vz * up->vz) / 4096;
        cross->vx = (n->vy * up->vz - up->vy * n->vz) / 4096;
        cross->vy = (up->vx * n->vz - n->vx * up->vz) / 4096;
        cross->vz = (n->vx * up->vy - up->vx * n->vy) / 4096;
        sn = SquareRoot0(cross->vx * cross->vx + cross->vy * cross->vy + cross->vz * cross->vz);
        VectorNormalSS(cross, axis);
        if (!axis->vx && !axis->vy && !axis->vz) {
            s->plane.rot[0][0] = 0x1000;
            s->plane.rot[0][1] = 0;
            s->plane.rot[0][2] = 0;
            s->plane.rot[1][0] = 0;
            s->plane.rot[1][1] = 0x1000;
            s->plane.rot[1][2] = 0;
            s->plane.rot[2][0] = 0;
            s->plane.rot[2][1] = 0;
            s->plane.rot[2][2] = 0x1000;
        } else {
            ax = axis->vx;
            ay = axis->vy;
            az = axis->vz;
            xx = ax * ax;
            yy = ay * ay;
            zz = az * az;
            xy = ax * ay;
            xz = ax * az;
            yz = ay * az;
            xs = ax * sn;
            ys = ay * sn;
            zs = az * sn;
            c1 = 0x1000 - cs;
            s->plane.rot[0][0] = (xx + cs * ((0x1000000 - xx) / 4096)) / 4096;
            s->plane.rot[0][1] = (xy / 4096 * c1 - zs) / 4096;
            s->plane.rot[0][2] = (xz / 4096 * c1 + ys) / 4096;
            s->plane.rot[1][0] = (xy / 4096 * c1 + zs) / 4096;
            s->plane.rot[1][1] = (yy + cs * ((0x1000000 - yy) / 4096)) / 4096;
            s->plane.rot[1][2] = (yz / 4096 * c1 - xs) / 4096;
            s->plane.rot[2][0] = (xz / 4096 * c1 - ys) / 4096;
            s->plane.rot[2][1] = (yz / 4096 * c1 + xs) / 4096;
            s->plane.rot[2][2] = (zz + cs * ((0x1000000 - zz) / 4096)) / 4096;
        }
        parts = (Part *)((unsigned char *)model->base + model->parts);
        for (k = 0; k < model->nparts; k++)
            parts[k].visible = 0;
        break;
    case 1:
        v = (short *)0x1F800200;
        to = (MATRIX *)0x1F800208;
        rot = (MATRIX *)0x1F800228;
        back = (MATRIX *)0x1F800248;
        part = (MATRIX *)0x1F800268;
        parts = (Part *)((unsigned char *)model->base + model->parts);
        mats = (MATRIX *)model->work;
        to->m[2][2] = 0x1000;
        to->m[1][1] = 0x1000;
        to->m[0][0] = 0x1000;
        to->t[2] = 0;
        to->t[1] = 0;
        to->t[0] = 0;
        to->m[2][1] = 0;
        to->m[2][0] = 0;
        to->m[1][2] = 0;
        to->m[1][0] = 0;
        to->m[0][2] = 0;
        to->m[0][1] = 0;
        rot->t[2] = 0;
        rot->t[1] = 0;
        rot->t[0] = 0;
        back->t[2] = 0;
        back->t[1] = 0;
        back->t[0] = 0;
        undo = (MATRIX *)0x1F800288;
        v[0] = s->plane.normal[0];
        v[1] = s->plane.normal[1];
        v[2] = s->plane.normal[2];
        v[3] = 0;
        for (i = 0; i < model->nparts; i++) {
            to->t[0] = -s->plane.point[0];
            to->t[1] = -s->plane.point[1];
            to->t[2] = -s->plane.point[2];
            rot->m[0][0] = s->plane.rot[0][0];
            rot->m[0][1] = s->plane.rot[0][1];
            rot->m[0][2] = s->plane.rot[0][2];
            rot->m[1][0] = s->plane.rot[1][0];
            rot->m[1][1] = s->plane.rot[1][1];
            rot->m[1][2] = s->plane.rot[1][2];
            rot->m[2][0] = s->plane.rot[2][0];
            rot->m[2][1] = s->plane.rot[2][1];
            rot->m[2][2] = s->plane.rot[2][2];
            gte_CompMatrix_r(to, &mats[parts[i].bone], part);
            gte_CompMatrix_r(rot, part, part);
            to->t[0] = s->plane.point[0];
            to->t[1] = s->plane.point[1];
            to->t[2] = s->plane.point[2];
            TransposeMatrix(rot, back);
            gte_CompMatrix_r(mats, to, undo);
            gte_CompMatrix_r(undo, back, undo);
            world_draw_part_reflected(&parts[i], (SVECTOR *)v, part, undo);
        }
        return 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_fx_reflect);
#endif

/* Draws a part reflected: its vertices turned by `turn` and kept on one side of the plane (z cleared past it; the
 * side by whether `plane` points straight down), projected by `view`, then its polygons linked. */
#ifdef NATIVE
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_ldsxy3_r(a, b, c) (gte_write(12, (a)), gte_write(13, (b)), gte_write(14, (c)))
#define gte_ldsz3_r(a, b, c) (gte_write(17, (a)), gte_write(18, (b)), gte_write(19, (c)))
#define gte_nclip() gte_cmd(0x1400006)
#else
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_ldsxy3_r(a, b, c) __asm__ volatile("mtc2 %0, $12\nmtc2 %2, $14\nmtc2 %1, $13" : : "r"(a), "r"(b), "r"(c))
#define gte_ldsz3_r(a, b, c) __asm__ volatile("mtc2 %0, $17\nmtc2 %1, $18\nmtc2 %2, $19" : : "r"(a), "r"(b), "r"(c))
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#endif
#define FX_QUADS(T, step, check_d)                                                                                     \
    for (i = 0; i < n; i++, prim += sizeof(T), rec += step) {                                                          \
        T *poly = (T *)prim;                                                                                           \
        FieldVert *a, *b, *c, *d;                                                                                      \
        unsigned int w;                                                                                                \
        int xa, xb, xc, xd;                                                                                            \
                                                                                                                       \
        w = *rec;                                                                                                      \
        a = &verts[w & 0xFF];                                                                                          \
        b = &verts[(w & 0xFF00) >> 8];                                                                                 \
        c = &verts[w >> 16 & 0xFF];                                                                                    \
        d = &verts[w >> 24];                                                                                           \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        xd = d->sxy;                                                                                                   \
        gte_ldsxy3_r(xa, xb, xc);                                                                                      \
        gte_nclip();                                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        *(int *)&poly->x3 = xd;                                                                                        \
        if (gte_mfc2_nop(24) <= 0 || !(a->z || b->z || c->z || (check_d && d->z)))                                     \
            setaddr(poly, 0);                                                                                          \
        else                                                                                                           \
            addPrim(ot + ((a->sz + b->sz + c->sz + d->sz) >> 4), poly);                                                \
    }
#define FX_TRIS(T, step)                                                                                               \
    for (i = 0; i < n; i++, prim += sizeof(T), rec += step) {                                                          \
        T *poly = (T *)prim;                                                                                           \
        FieldVert *a, *b, *c;                                                                                          \
        unsigned int w;                                                                                                \
        int xa, xb, xc, otz;                                                                                           \
                                                                                                                       \
        w = *rec;                                                                                                      \
        a = &verts[w & 0xFF];                                                                                          \
        b = &verts[(w & 0xFF00) >> 8];                                                                                 \
        c = &verts[w >> 16 & 0xFF];                                                                                    \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        gte_ldsxy3_r(xa, xb, xc);                                                                                      \
        gte_nclip();                                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        if (gte_mfc2_nop(24) <= 0 || !(a->z || b->z || c->z)) {                                                        \
            setaddr(poly, 0);                                                                                          \
        } else {                                                                                                       \
            gte_ldsz3_r(a->sz, b->sz, c->sz);                                                                          \
            gte_avsz3();                                                                                               \
            otz = gte_mfc2_nop(7);                                                                                     \
            addPrim(ot + otz, poly);                                                                                   \
        }                                                                                                              \
    }
void world_draw_part_reflected(Part *part, SVECTOR *plane, MATRIX *turn, MATRIX *view)
{
    unsigned int *ot = D_800C7530;
    FieldVert *verts;
    FieldVert *v;
    unsigned int *rec;
    char *prim;
    unsigned int counts, i, n;
    int down;

    gte_SetRotTrans(turn);
    rec = (unsigned int *)part->base + 1;
    n = part->nverts;
    verts = D_800C80BC;
    down = plane->vx == 0 && plane->vy == 0 && plane->vz == -0x1000;
    for (i = 0; i < n; i++) {
        v = &verts[i];
        gte_ldv0_r(rec);
        gte_rt();
        rec += 2;
        gte_stsv_r(&v->x);
        if (down) {
            if (v->z > 0)
                v->z = 0;
        } else {
            if (v->z < 0)
                v->z = 0;
        }
    }
    gte_SetRotTrans(view);
    for (i = 0; i < n; i++) {
        gte_ldv0_r(&verts[i].x);
        gte_rtps();
        gte_stsxy_r(&verts[i].sxy);
        gte_stsz_r(&verts[i].sz);
    }
    prim = part->prims;
    if (D_800C752C[0])
        prim += part->size;
    counts = *(unsigned int *)&part->n_gt4;
    n = counts & 0xFF;
    FX_QUADS(POLY_GT4, 6, 1)
    n = (counts & 0xFF00) >> 8;
    FX_TRIS(POLY_GT3, 5)
    n = counts >> 16 & 0xFF;
    FX_QUADS(POLY_FT4, 3, 1)
    n = counts >> 24;
    FX_TRIS(POLY_FT3, 3)
    counts = *(unsigned int *)&part->n_f3;
    n = counts & 0xFF;
    FX_TRIS(POLY_F3, 2)
    n = (counts & 0xFF00) >> 8;
    FX_QUADS(POLY_F4, 2, 0)
    n = counts >> 16 & 0xFF;
    FX_TRIS(POLY_G3, 4)
    n = counts >> 24;
    FX_QUADS(POLY_G4, 5, 0)
}
#undef FX_QUADS
#undef FX_TRIS
#undef gte_avsz3
#undef gte_ldsxy3_r
#undef gte_ldsz3_r
#undef gte_nclip

/* Lights a model's vertex colours once (b: the back colour, the light colours by column, then the light directions),
 * each visible part with the lights turned into its bone's space. */
int world_light_figure(Figure *m, unsigned char *b)
{
    MATRIX light;
    MATRIX *color;
#ifndef NATIVE
    SVECTOR unused[7]; /* never used, but the game keeps its stack room */
#endif
    MATRIX *lm;
    MATRIX *bones = (MATRIX *)m->work;
    Part *parts = (Part *)(m->parts + m->base);
    unsigned int i;

    gte_SetBackColor(b[0], b[1], b[2]);
    color = (MATRIX *)0x1F800200;
    color->m[0][0] = b[3] << 4;
    color->m[1][0] = b[4] << 4;
    color->m[2][0] = b[5] << 4;
    color->m[0][1] = b[6] << 4;
    color->m[1][1] = b[7] << 4;
    color->m[2][1] = b[8] << 4;
    color->m[0][2] = b[9] << 4;
    color->m[1][2] = b[10] << 4;
    color->m[2][2] = b[11] << 4;
    color->t[0] = color->t[1] = color->t[2] = 0;
    gte_SetColorMatrix_r(color);
    light.m[0][0] = b[12] | b[13] << 8;
    light.m[0][1] = b[14] | b[15] << 8;
    light.m[0][2] = b[16] | b[17] << 8;
    light.m[1][0] = b[18] | b[19] << 8;
    light.m[1][1] = b[20] | b[21] << 8;
    light.m[1][2] = b[22] | b[23] << 8;
    light.m[2][0] = b[24] | b[25] << 8;
    light.m[2][1] = b[26] | b[27] << 8;
    light.m[2][2] = b[29] << 8 | b[28];
    light.t[0] = light.t[1] = light.t[2] = 0;
    for (i = 0; i < m->nparts; i++) {
        if (parts[i].visible) {
            lm = (MATRIX *)0x1F800220;
            gte_CompMatrix_r(&light, &bones[parts[i].bone], lm);
            gte_SetLightMatrix_r(lm);
        }
        world_light_part_prims(&parts[i]);
    }
    return 1;
}

#ifdef NON_MATCHING
/* NON_MATCHING: register allocation: the game moves p to t8 and gives a0 to the source pointer, so every register is
 * shifted (as FIELD's twin). */
/* Lights a part's colours in the buffer being built with nccs (the light, colour and back colour matrices set): each
 * polygon's stored colour by its normal, into the primitives already linked, keeping their kinds. */
#define LIGHT(T, step, corners, pitch)                                                                                 \
    for (i = 0; i < n; i++, out += sizeof(T), src = (PolyRGB *)((char *)src + step)) {                                 \
        T *poly = (T *)out;                                                                                            \
                                                                                                                       \
        if (*(int *)poly) {                                                                                            \
            PolyRGB *s = src;                                                                                          \
            unsigned char code = poly->code;                                                                           \
            unsigned char *rgb = &poly->r0;                                                                            \
                                                                                                                       \
            for (j = 0; j < corners; j++, rgb += pitch) {                                                              \
                gte_ldv0_r(&normals[src->c[j][3]]);                                                                    \
                gte_ldrgb_r(s->c[j]);                                                                                  \
                gte_nccs();                                                                                            \
                gte_strgb(22, rgb);                                                                                    \
            }                                                                                                          \
            poly->code = code;                                                                                         \
        }                                                                                                              \
    }
#define LIGHT1(T, step)                                                                                                \
    for (i = 0; i < n; i++, out += sizeof(T), src = (PolyRGB *)((char *)src + step)) {                                 \
        T *poly = (T *)out;                                                                                            \
        unsigned char *rgb = &poly->r0;                                                                                \
                                                                                                                       \
        if (*(int *)poly) {                                                                                            \
            unsigned char code = poly->code;                                                                           \
                                                                                                                       \
            gte_ldv0_r(&normals[src->c[0][3]]);                                                                        \
            gte_ldrgb_r(src->c[0]);                                                                                    \
            gte_nccs();                                                                                                \
            gte_strgb(22, rgb);                                                                                        \
            poly->code = code;                                                                                         \
        }                                                                                                              \
    }
void world_light_part_prims(Part *p)
{
    SVECTOR *normals = D_800C7938;
    PolyRGB *src = (PolyRGB *)(p->base + p->polys);
    char *out = p->prims;
    unsigned int i, j, n, counts;

    if (D_800C752C[0])
        out += p->size;
    counts = *(unsigned int *)&p->n_gt4;
    n = counts & 0xFF;
    LIGHT(POLY_GT4, 0x18, 4, 12)
    n = (counts & 0xFF00) >> 8;
    LIGHT(POLY_GT3, 0x14, 3, 12)
    n = counts >> 16 & 0xFF;
    LIGHT1(POLY_FT4, 0xC)
    n = counts >> 24;
    LIGHT1(POLY_FT3, 0xC)
    counts = *(unsigned int *)&p->n_f3;
    n = counts & 0xFF;
    LIGHT1(POLY_F3, 8)
    n = (counts & 0xFF00) >> 8;
    LIGHT1(POLY_F4, 8)
    n = counts >> 16 & 0xFF;
    LIGHT(POLY_G3, 0x10, 3, 8)
    n = counts >> 24;
    LIGHT(POLY_G4, 0x14, 4, 8)
}
#undef LIGHT
#undef LIGHT1
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world_figure", world_light_part_prims);
#endif

/* The bytes a figure's work area takes: its bones' matrices and each part's two primitive buffers. */
int world_figure_work_size(Figure *m)
{
    unsigned int i;
    int size = m->nbones * 32;
    Part *parts = (Part *)(m->parts + m->base);

    for (i = 0; i < m->nparts; i++)
        size += parts[i].size * 2;
    return size;
}
