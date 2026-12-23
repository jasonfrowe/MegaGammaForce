#include <fcntl.h>
#include <rp6502.h>
#include <string.h>
#include <unistd.h>
#include "bg.h"
#include "game.h"
#include "hud.h"
#include "screen.h"
#include "sprites.h"
#include "stage.h"

/* As in vgm.c: stdio.h is a lot to bring in for this. */
#ifndef SEEK_SET
#define SEEK_SET 0
#endif

/* Out of the zero page, which the game makes better use of. */
#define SLOW __attribute__((section(".bss.scr")))

uint8_t scr_pages;
static SLOW scr_head_t head;
static SLOW scr_pic_t pic;
static int fd = -1;
static SLOW uint8_t pic_n;
static SLOW palette_t hud_pal; /* the text's palette, at full brightness */
static SLOW uint16_t moving[4]; /* the moving colours now, likewise */
static SLOW uint8_t tick, step;

/* A fade: the level now, where it goes, and the frames to the next. */
static SLOW uint8_t level, pace, wait;
enum
{
    ST_OFF,
    ST_OUT,  /* fading out, for good */
    ST_NEXT, /* fading out, then picture pic_n */
    ST_DARK,
    ST_LOAD,
    ST_IN,
    ST_ON,
};
static SLOW uint8_t state;
static SLOW uint16_t load_at, load_left;

#define PIC_ANIM sizeof(scr_pic_t)
#define PIC_PALETTES (PIC_ANIM + SCR_ANIM)
#define PIC_PIXELS (PIC_PALETTES + SCR_LEVELS * sizeof(((scr_xram_t *)0)->palette))
#define LOAD_CHUNK 4096 /* a frame's */

static void seek_pic(uint16_t at)
{
    lseek(fd, (long)(head.pic_at[pic_n] + at), SEEK_SET);
}

static uint16_t dimmed(uint16_t c)
{
    uint8_t r = (uint8_t)((uint8_t)(c & 31) * level) >> 3;
    uint8_t g = (uint8_t)((uint8_t)((c >> 6) & 31) * level) >> 3;
    uint8_t b = (uint8_t)((uint8_t)(c >> 11) * level) >> 3;
    return COLOR_FROM_RGB5(r, g, b) | (c & COLOR_ALPHA_MASK);
}

static void put_moving(void)
{
    RIA.addr0 = XRAM_SCR(palette) + pic.anim_first * 2;
    RIA.step0 = 1;
    for (uint8_t i = 0; i < pic.anim_n; i++) {
        uint16_t c = dimmed(moving[i]);
        RIA.rw0 = (uint8_t)c;
        RIA.rw0 = (uint8_t)(c >> 8);
    }
}

void scr_anim_step(uint8_t s)
{
    step = s;
    uint8_t n = pic.anim_n * 2;
    xram0_read(moving, XRAM_SCR(anim) + (uint16_t)s * n, n);
    put_moving();
}

/* All the colours at this level: the picture's are in the file, worked out. */
static void put_level(void)
{
    if (level) {
        seek_pic((uint16_t)(PIC_PALETTES + (uint16_t)(level - 1) * 512));
        read_xram(XRAM_SCR(palette), 512, fd);
        put_moving();
    } else {
        xram0_set(XRAM_SCR(palette), 0, 512);
    }
    palette_t p;
    for (uint8_t i = 0; i < 16; i++)
        p.c[i] = dimmed(hud_pal.c[i]);
    xram0_write(PAL_ADDR(PAL_HUD), &p, sizeof(p));
}

/* True once the fade is where it goes. */
static bool fade(uint8_t to)
{
    if (level == to)
        return true;
    if (--wait)
        return false;
    wait = pace;
    level += level < to ? 1 : -1;
    put_level();
    return level == to;
}

void scr_open(const char *file, uint8_t p)
{
    xram0_read(&hud_pal, PAL_ADDR(PAL_HUD), sizeof(hud_pal));
    memset(&head, 0, sizeof(head));
    fd = open(file, O_RDONLY);
    if (fd >= 0)
        read(fd, &head, sizeof(head));
    scr_pages = head.pages_n;
    stage_forget();
    spr_hide_all();
    spr_commit();
    level = 0;
    put_level();
    scr_clear(0, HUD_ROWS);
    bg_layer_hide();
    mode3_config_t cfg = {
        .y_pos_px = PF_H, /* off the canvas */
        .width_px = 320,
        .height_px = 1,
        .xram_data_ptr = XRAM_SCR(pixels),
        .xram_palette_ptr = XRAM_SCR(palette),
    };
    xram0_write(XRAM_SCR(config), &cfg, sizeof(cfg));
    xreg_vga_mode3(MODE3_8BPP, XRAM_SCR(config), 0);
    pic_n = 0;
    pace = wait = p;
    state = ST_DARK;
    frame_loaded = true;
}

void scr_picture(uint8_t n, uint8_t p)
{
    pic_n = n;
    pace = wait = p;
    state = ST_NEXT;
}

void scr_fade_out(uint8_t p)
{
    pace = wait = p;
    state = ST_OUT;
}

void scr_slide(int16_t x)
{
    xram0_poke16(XRAM_SCR(config) + offsetof(mode3_config_t, x_pos_px), (uint16_t)x);
}

static void load_begin(void)
{
    seek_pic(0);
    read(fd, &pic, sizeof(pic));
    read_xram(XRAM_SCR(anim), SCR_ANIM, fd);
    xram0_poke16(XRAM_SCR(config) + offsetof(mode3_config_t, y_pos_px), (uint16_t)pic.y);
    xram0_poke16(XRAM_SCR(config) + offsetof(mode3_config_t, height_px), pic.height);
    load_at = XRAM_SCR(pixels);
    load_left = pic.height * 320u;
    tick = 0;
    scr_anim_step(0);
}

/* The next part of the picture; the music plays on meanwhile, and a page may
 * have been read since the last. */
static bool load_more(void)
{
    seek_pic((uint16_t)(PIC_PIXELS + load_at - XRAM_SCR(pixels)));
    int got = read_xram(load_at, load_left < LOAD_CHUNK ? load_left : LOAD_CHUNK, fd);
    if (got <= 0)
        return true;
    load_at += (uint16_t)got;
    load_left -= (uint16_t)got;
    return load_left == 0;
}

static void animate(void)
{
    if (!pic.rate || ++tick < pic.rate)
        return;
    tick = 0;
    scr_anim_step((uint8_t)(step + 1) < pic.steps ? (uint8_t)(step + 1) : pic.loop);
}

uint8_t scr_update(void)
{
    if (fd < 0)
        return SCR_OFF; /* no file, no screen */
    switch (state) {
    case ST_OUT:
        if (!fade(0))
            return SCR_BUSY;
        state = ST_OFF;
        /* fall through */
    case ST_OFF:
        return SCR_OFF;
    case ST_NEXT:
        if (fade(0))
            state = ST_DARK;
        return SCR_BUSY;
    case ST_DARK:
        frame_loaded = true;
        load_begin();
        state = ST_LOAD;
        return SCR_DARK;
    case ST_LOAD:
        frame_loaded = true;
        if (load_more())
            state = ST_IN;
        return SCR_BUSY;
    case ST_IN:
        if (fade(SCR_LEVELS))
            state = ST_ON;
        return SCR_ON;
    default:
        animate();
        return SCR_ON;
    }
}

void scr_close(void)
{
    if (fd >= 0)
        close(fd);
    fd = -1;
    state = ST_OFF;
    spr_hide_all();
    spr_commit();
    /* Plane 0 is the game's again, showing nothing until a stage is loaded. */
    bg_init();
    xram0_write(PAL_ADDR(PAL_HUD), &hud_pal, sizeof(hud_pal));
    hud_init();
}

void scr_page_read(uint8_t page, void *to, uint8_t n)
{
    lseek(fd, (long)(head.pages_at + (uint32_t)page * SCR_PAGE), SEEK_SET);
    read(fd, to, n);
}

void scr_page_load(uint8_t page)
{
    lseek(fd, (long)(head.pages_at + (uint32_t)page * SCR_PAGE), SEEK_SET);
    read_xram(XRAM_SCR(page), SCR_PAGE, fd);
}

void scr_text(uint8_t col, uint8_t row, const char *s, uint8_t fg)
{
    hud_text(col, row, s, fg, HC_CLEAR);
}

void scr_center(uint8_t row, const char *s, uint8_t fg)
{
    scr_clear(row, 1);
    scr_text((uint8_t)((HUD_COLS - strlen(s)) / 2), row, s, fg);
}

void scr_clear(uint8_t row, uint8_t n)
{
    while (n--)
        hud_fill(0, row++, HUD_COLS, ' ', HC_WHITE, HC_CLEAR);
}
