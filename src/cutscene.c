#include <rp6502.h>
#include "cutscene.h"
#include "game.h"
#include "hud.h"
#include "input.h"
#include "music.h"
#include "screen.h"
#include "sfx.h"

/*
 * A scene is pages of a picture over teletype text, a letter a frame. A
 * button finishes the page, then turns it; Start skips the scene. A page with
 * another picture comes through black; a portrait slides in from the left.
 *
 *   0-15   the picture (screen.c: rows 2-14)
 *   16     a rule
 *   17     the callsign
 *   19-26  8 lines
 */
#define TEXT_COL 2
#define CALL_ROW 17
#define PROMPT_COL 38
#define PROMPT_ROW 27

#define PACE_SCENE 2 /* frames a step of a fade */
#define PACE_PAGE 1
#define SLIDE 96 /* pixels a portrait comes in from */

#define SLOW __attribute__((section(".bss.scr")))

volatile uint8_t no_cutscenes;

static SLOW uint8_t page, page_pic, text_col, text_row, prompt_timer;
static SLOW uint16_t text; /* the next letter, in XRAM */
static SLOW bool briefing, leaving;
static SLOW int16_t slide;

#pragma clang section text=".ovlS.text" rodata=".ovlS.rodata"

static void page_begin(void)
{
    scr_clear(CALL_ROW, HUD_ROWS - CALL_ROW);
    hud_fill(0, 16, HUD_COLS, 0xCD, HC_ORANGE, HC_CLEAR);
    text = XRAM_SCR(page) + 1;
    text_col = TEXT_COL;
    text_row = CALL_ROW;
    prompt_timer = 0;
}

/* A letter, or the end of a line. False at the end of the page. */
static bool type(void)
{
    uint8_t c = xram0_peek8(text);
    if (!c)
        return false;
    text++;
    if (c == '\n') {
        text_row += text_row == CALL_ROW ? 2 : 1;
        text_col = TEXT_COL;
        return true;
    }
    if (c != ' ' && (text_col & 1))
        sfx_play(SFX_BLIP, SFX_PRI_FIRE);
    hud_fill(text_col++, text_row, 1, c, text_row == CALL_ROW ? HC_ORANGE : HC_WHITE, HC_CLEAR);
    return true;
}

__attribute__((noinline)) void cutscene_start(uint8_t n)
{
    static char file[] = "ROM:scene0.bin";
    file[9] = (char)('0' + n);
    scr_open(file, PACE_SCENE);
    page = page_pic = 0;
    leaving = false;
    slide = 0;
    scr_page_load(0);
    /* A briefing has a page for its sector first, then the speakers'. */
    briefing = n >= 1 && n <= 6 && n != 5;
    music_play(n == SCENE_EPILOGUE ? "ROM:Epilogue.vgm"
               : n == 0            ? "ROM:Prologue.vgm"
               : briefing          ? "ROM:Briefing.vgm"
                                   : "ROM:ActBreak.vgm");
}

static void leave(void)
{
    leaving = true;
    scr_fade_out(PACE_SCENE);
}

static void next_page(void)
{
    if (++page >= scr_pages) {
        leave();
        return;
    }
    scr_page_load(page);
    uint8_t p = xram0_peek8(XRAM_SCR(page));
    if (p == page_pic) {
        page_begin();
    } else {
        page_pic = p;
        scr_picture(p, PACE_PAGE);
    }
}

__attribute__((noinline)) bool cutscene_update(void)
{
    uint8_t s = scr_update();
    if (s == SCR_OFF)
        return false;
    if (s == SCR_DARK) {
        page_begin();
        slide = briefing && page_pic ? -SLIDE : 0;
        scr_slide(slide);
    }
    if (!leaving && (in_pressed & IN_START)) {
        leave();
        return true;
    }
    if (s != SCR_ON || leaving)
        return true;
    if (slide) {
        slide += (7 - slide) >> 3; /* an eighth of the way a frame */
        scr_slide(slide);
    }
    bool fire = (in_pressed & IN_FIRE) != 0;
    if (type()) {
        if (fire)
            while (type())
                ;
        return true;
    }
    if (fire) {
        next_page();
        return true;
    }
    if ((prompt_timer++ & 15) == 0)
        hud_fill(PROMPT_COL, PROMPT_ROW, 1, (prompt_timer & 16) ? ' ' : 0x10, HC_YELLOW, HC_CLEAR);
    return true;
}

#pragma clang section text="" rodata=""
