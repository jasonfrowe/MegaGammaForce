#ifndef SCREEN_H
#define SCREEN_H

#include <stdbool.h>
#include <stdint.h>
#include "xram.h"

/*
 * The screens outside the game that have a picture: the story's, the high
 * scores and the jukebox. Each is a ROM file (tools/mkstory.py), whose
 * picture goes where the stage and its boss were in XRAM, 256 colours on
 * plane 0. Text is the HUD's, over all 40 columns.
 */

#define SCR_PICS 4
#define SCR_PAGE 384
#define SCR_ANIM 512
#define SCR_LEVELS 8 /* of brightness, but for black */

/* What a file starts with. */
typedef struct
{
    uint32_t pic_at[SCR_PICS];
    uint32_t pages_at;
    uint8_t pages_n, spare;
} scr_head_t;
_Static_assert(sizeof(scr_head_t) == 22, "scr_head_t must match mkstory.py's write()");

/* And a picture. Then come its moving colours, the palettes for each level
 * of brightness, and its pixels. */
typedef struct
{
    uint16_t height;
    int16_t y;
    uint8_t anim_first, anim_n; /* the palette entries that move */
    uint8_t rate;               /* frames a step; 0: scr_anim_step() */
    uint8_t loop, steps;        /* the step to go back to, and how many */
    uint8_t spare;
} scr_pic_t;
_Static_assert(sizeof(scr_pic_t) == 10, "scr_pic_t must match mkstory.py's picture()");

/* What is at XRAM_BANK, while a screen is up. */
typedef struct
{
    uint16_t palette[256];
    uint16_t anim[SCR_ANIM / 2];
    mode3_config_t config;
    uint8_t page[SCR_PAGE];
    uint8_t pixels[104][320];
} scr_xram_t;
_Static_assert(sizeof(scr_xram_t) <= XRAM_BANK_SIZE, "a screen does not fit in XRAM");
#define XRAM_SCR(member) (XRAM_BANK + offsetof(scr_xram_t, member))

/* scr_update() says how it goes. */
enum
{
    SCR_OFF,  /* faded out */
    SCR_DARK, /* black, for one frame: change the text now */
    SCR_BUSY, /* fading out, or the picture is loading */
    SCR_ON,   /* there, or fading in */
};

extern uint8_t scr_pages; /* in the file */

/* Black at once; then picture 0 loads, a part each frame, and fades in. A
 * step of a fade, of SCR_LEVELS, takes pace frames. */
void scr_open(const char *file, uint8_t pace);
/* Fade to picture n. */
void scr_picture(uint8_t n, uint8_t pace);
void scr_fade_out(uint8_t pace);
uint8_t scr_update(void);
/* Give the display back to the game, whose stage needs loading again. */
void scr_close(void);
/* The picture's moving colours, as they are at a step. */
void scr_anim_step(uint8_t step);
/* Move the picture sideways. */
void scr_slide(int16_t x);
/* Part of a page: into RAM, or all of it into XRAM. */
void scr_page_read(uint8_t page, void *to, uint8_t n);
void scr_page_load(uint8_t page);
void scr_text(uint8_t col, uint8_t row, const char *s, uint8_t fg);
void scr_center(uint8_t row, const char *s, uint8_t fg);
void scr_clear(uint8_t row, uint8_t n);

#endif
