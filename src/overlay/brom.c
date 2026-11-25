/* BATTLE/BROM.X, 0x800A0000-0x800A06B4 (its data follows to 0x800A06CC): a debug battle selector. The main loop runs
 * it in mode 4, which nothing in the retail game sets. It shows TITLE.BIN (a gzipped picture) with a battle number:
 * up and down step it by 1, left and right by 10. Start or circle runs that battle; select goes back to the field;
 * triangle recomputes the party's stats. GCC 2.7.2, ASPSX 2.34, -G0. */

#include "common.h"
#include "main.h"
#include "menu.h"

extern unsigned char brom_label[8];  /* the number's label, in the game's text */
extern unsigned char brom_digits[8]; /* "0000" and the end of the text: the number is added digit by digit */
extern RECT brom_text_rect;          /* x is where the label goes; the rect is cleared to white each frame */
extern DRAWENV brom_draw;
extern DISPENV brom_disp;
extern unsigned char brom_text[2][0x2000];
extern unsigned int brom_ot[2];

extern volatile short frame;
extern unsigned short D_800707BC; /* the battle to run */
extern volatile unsigned short D_80095DD4; /* set while a CD read runs */

void func_80043938(int mode);
void func_80043BA8(int mode);
void SetDispMask(int mask);
void SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);
void func_80043814(DRAWENV *env, int x, int y, int w, int h);
void func_8001C980(void);
void party_effects_sum(void);
void func_80025174(void);
void func_80026090(void);
void func_80014540(void);
void func_80027354(int x, int y, unsigned char *text, int pal);
void func_80044000(RECT *r, void *p);
int gunzip(unsigned char *src, unsigned char *dst);

void brom_select_battle(void);
int brom_show_image(unsigned short *img, int x, int y);
void brom_convert_image(unsigned short *img);

void brom_init_screen(void)
{
    func_80043938(0);
    func_80043BA8(0);
    SetDispMask(1);
    SetDefDispEnv(&brom_disp, 0, 232, 320, 240);
    func_80043814(&brom_draw, 0, 240, 320, 224);
    brom_disp.isrgb24 = 0;
    brom_draw.dfe = 1;
    brom_draw.dtd = 0;
    brom_draw.isbg = 0;
    brom_draw.tpage = 0;
    VSync(0);
    func_800444AC(&brom_disp);
    PutDrawEnv(&brom_draw);
}

void brom_main(void)
{
    while (D_80095DD4)
        ;
    frame = 1;
    brom_init_screen();
    brom_select_battle();
    if (D_800707BE)
        game_mode = 2;
    else {
        game_mode = 1;
        func_80014540();
    }
}

/* The read callback: unpack the picture and show it centred. */
void brom_title_read(void)
{
    if (gunzip((unsigned char *)0x801B0000, (unsigned char *)0x801C0000) > 0) {
        brom_convert_image((unsigned short *)0x801C0000);
        brom_show_image((unsigned short *)0x801C0000, -1, -1);
    }
}

void brom_select_battle(void)
{
    unsigned char text[0x60]; /* the number's text; the game's frame keeps this much */
    int done = 0, repeat = 0, id = D_800707BC;
    int i, buf, held, last, pressed, n;
    unsigned int k;

    D_800707BE = 0;
    func_8001C980();
    func_8001C980();
    for (i = 0; i < 3; i++) {
        func_80020058(i);
        member_update(i);
    }
    party_effects_sum();
    while (!done) {
        repeat = 0;
        last = 0;
        read_disc_file(4, (void *)0x801B0000, brom_title_read);
        wait_disc_read(0);
        for (buf = 0;;) {
            held = func_8001C808();
            pressed = (last ^ held) & held;
            func_8004418C(&brom_ot[buf], 1);
            func_80026A00(&brom_ot[buf]);
            func_800269C0(brom_text[buf]);
            /* held for 10 frames: everything held counts as pressed each frame */
            if (last == held) {
                if (repeat++ >= 9)
                    pressed = last;
            } else
                repeat = 0;
            last = held;
            if (pressed & 0x100) {
                done = 1;
                break;
            }
            if (pressed & 0x820) {
                D_800707BE = 0x8000;
                done = 1;
                break;
            }
            if (!(pressed & 0x20)) {
                if (pressed & 0x10) {
                    func_80020058(0);
                    member_update(0);
                    func_80020058(1);
                    member_update(1);
                    func_80020058(2);
                    member_update(2);
                    party_effects_sum();
                    func_80025174();
                    func_80026090();
                    func_80020058(0);
                    member_update(0);
                    func_80020058(1);
                    member_update(1);
                    func_80020058(2);
                    member_update(2);
                    party_effects_sum();
                    break;
                }
                if (pressed & 0x1000)
                    id++;
                else if (pressed & 0x4000)
                    id--;
                else if (pressed & 0x8000) {
                    if (id >= 0)
                        id += 10;
                    else
                        id = 0;
                } else if (pressed & 0x2000)
                    id -= 10;
            }
            if (id < 0)
                id = 0;
            else if (id >= 0x400)
                id = 0x3FF;
            n = id;
            for (k = 0; k < 8; k++)
                text[k] = brom_digits[k];
            for (k = 4; n; n /= 10)
                text[--k] += n % 10;
            func_80027354(brom_text_rect.x, 0xB2, brom_label, 0);
            func_80027354(brom_text_rect.x + 0x30, 0xB2, text, 0);
            ClearImage(&brom_text_rect, 0xFF, 0xFF, 0xFF);
            func_8004433C(&brom_ot[buf]);
            buf ^= 1;
            DrawSync(0);
            VSync(2);
        }
    }
    D_800707BC = id;
}

/* A pixel's low and high five bits swapped: red and blue. */
unsigned short brom_swap_red_blue(unsigned short c)
{
    int mid = c & 0x3E0, low = c & 0x1F, high = (c & 0x7C00) >> 10;

    return low << 10 | (high | mid);
}

/* "RAW RGB ", then the width and height and the pixels, all big-endian and red in the high bits: to the PS1's. */
void brom_convert_image(unsigned short *img)
{
    unsigned short w, h;
    int i;

    w = img[4] >> 8 | img[4] << 8;
    h = img[5] >> 8 | img[5] << 8;
    for (i = 0; i < w * h; i++)
        img[6 + i] = brom_swap_red_blue((unsigned short)(img[6 + i] >> 8 | img[6 + i] << 8));
}

/* Uploads a converted picture to the display buffer at (x, y), -1 to centre it. */
int brom_show_image(unsigned short *img, int x, int y)
{
    RECT r;
    unsigned short w, h;

    /* a wrong header returns the halfword that differs */
    if (img[0] != 0x4152)
        return img[0];
    if (img[1] != 0x2057)
        return img[1];
    if (img[2] != 0x4752)
        return img[2];
    if (img[3] != 0x2042)
        return img[3];
    w = img[4] >> 8 | img[4] << 8;
    h = img[5] >> 8 | img[5] << 8;
    if (x == -1)
        x = (320 - w) / 2;
    if (y == -1)
        y = (240 - h) / 2;
    r.x = x;
    r.y = y + 232;
    r.w = w;
    r.h = h;
    func_80044000(&r, &img[6]);
    return 0;
}
