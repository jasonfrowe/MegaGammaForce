#include <rp6502.h>
#include <string.h>
#include "game.h"
#include "hud.h"
#include "input.h"
#include "jukebox.h"
#include "music.h"
#include "screen.h"
#include "sprites.h"
#include "vgm.h"

/*
 *   0-7    the picture: JUKEBOX, a hue further on each drum hit
 *   10     the track's number      17-18  the chorus line
 *   12     its name                20-25  the meters, a voice a row
 *   14     what it is              27-28  the buttons
 *   15     playing or stopped
 *
 * The meters jump as a voice's channel is keyed (vgm_keyed), and fall.
 */
#define VOICES 6
#define BAR_ROW 20
#define BAR_MID 21   /* the first column right of the middle */
#define BAR_CELLS 14 /* each way from it, of two steps */
#define BAR_MAX (BAR_CELLS * 8)
enum
{
    LEAD,
    ARP,
    BASS,
    PAD,
    DRUMS,
    HATS,
};

#define SLOW __attribute__((section(".bss.scr")))

/* A track, as tools/mkstory.py packs it. */
typedef struct
{
    uint8_t spare;
    char file[24], name[24], line[24];
} track_t;
static SLOW track_t t;

SLOW volatile uint8_t jukebox_track; /* for test scripts */
static SLOW bool playing, leaving;
static SLOW uint8_t meter[VOICES], drawn[VOICES];
static SLOW uint8_t hue, beat, clock;

#pragma clang section text=".ovlJ.text" rodata=".ovlJ.rodata"

static void show(void)
{
    static const char on[] = "\x10 PLAYING \x11", off[] = "STOPPED";
    char s[] = "TRACK 00 OF 00";
    uint8_t n = jukebox_track + 1;
    s[6] = (char)('0' + n / 10);
    s[7] = (char)('0' + n % 10);
    s[12] = (char)('0' + scr_pages / 10);
    s[13] = (char)('0' + scr_pages % 10);
    scr_center(10, s, HC_ORANGE);
    scr_center(12, t.name, HC_WHITE);
    scr_center(14, t.line, HC_CYAN);
    scr_center(15, playing ? on : off, HC_GRAY);
}

static void pick(uint8_t n)
{
    jukebox_track = n;
    music_stop(); /* its file's name is about to change */
    scr_page_read(n, &t, sizeof(t));
    if (playing)
        music_play_once(t.file);
    show();
    frame_loaded = true;
}

__attribute__((noinline)) void jukebox_start(void)
{
    static const char file[] = "ROM:jukebox.bin";
    playing = leaving = false;
    hue = beat = clock = 0;
    memset(meter, 0, sizeof(meter));
    memset(drawn, 0, sizeof(drawn));
    scr_open(file, 2);
}

static void draw(void)
{
    static const char names[VOICES][6] = {"LEAD", "ARP", "BASS", "PAD", "DRUMS", "HATS"};
    static const char help1[] = "LEFT, RIGHT: TRACK   A/Z: PLAY OR STOP";
    static const char help2[] = "B/X: BACK TO THE TITLE";
    for (uint8_t v = 0; v < VOICES; v++)
        scr_text(1, BAR_ROW + v, names[v], HC_GRAY);
    scr_center(27, help1, HC_GRAY);
    scr_center(28, help2, HC_GRAY);
    pick(0);
}

/* A bar, from the middle both ways, half a cell a step. */
static void draw_bar(uint8_t v)
{
    static const uint8_t colour[VOICES] = {HC_PINK, HC_CYAN, HC_BLUE, HC_GREEN, HC_YELLOW, HC_ORANGE};
    uint8_t n = meter[v] >> 2;
    if (n == drawn[v])
        return;
    drawn[v] = n;
    uint8_t full = n >> 1, half = n & 1, rest = (uint8_t)(BAR_CELLS - full - half);
    uint8_t row = BAR_ROW + v, fg = colour[v], col = BAR_MID - BAR_CELLS;
    hud_fill(col, row, rest, ' ', fg, HC_CLEAR);
    col += rest;
    hud_fill(col, row, half, 0xDE, fg, HC_CLEAR);
    col += half;
    hud_fill(col, row, full * 2, 0xDB, fg, HC_CLEAR);
    col += full * 2;
    hud_fill(col, row, half, 0xDD, fg, HC_CLEAR);
    hud_fill(col + half, row, rest, ' ', fg, HC_CLEAR);
}

static void listen(void)
{
    /* The channel each voice plays on: gtools/musicgen's. The drums have two. */
    static const uint8_t channels[VOICES] = {0x01, 0x02, 0x04, 0x40, 0x18, 0x20};
    static const uint8_t fall[VOICES] = {3, 5, 3, 1, 5, 9}; /* a frame */
    uint8_t keyed = vgm_keyed;
    vgm_keyed = 0;
    for (uint8_t v = 0; v < VOICES; v++) {
        if (keyed & channels[v])
            meter[v] = BAR_MAX;
        else
            meter[v] = meter[v] > fall[v] ? meter[v] - fall[v] : 0;
        draw_bar(v);
    }
    if (keyed & channels[DRUMS]) {
        beat ^= 1;
        hue = hue == 5 ? 0 : hue + 1;
        scr_anim_step(hue);
    }
}

static void place(uint8_t i, int16_t x, int16_t y)
{
    spr[SPR_ENEMY + i].x_pos_px = x;
    spr[SPR_ENEMY + i].y_pos_px = y;
}

static void dance(void)
{
    /* The chorus line: each moves with a voice, the halves mirrored. */
    static const struct
    {
        uint8_t frame, pal, voice, x;
    } chorus[6] = {
        {ENEMY16_DART, PAL_ENEMY_RED, LEAD, 56},      {ENEMY16_SAUCER, PAL_ENEMY_BLUE, BASS, 92},
        {ENEMY16_DRONE, PAL_ENEMY_YELLOW, DRUMS, 128}, {ENEMY16_DRONE, PAL_ENEMY_YELLOW, DRUMS, 176},
        {ENEMY16_SAUCER, PAL_ENEMY_BLUE, BASS, 212},  {ENEMY16_DART, PAL_ENEMY_RED, LEAD, 248},
    };
    for (uint8_t k = 0; k < 6; k++) {
        uint8_t up = meter[chorus[k].voice];
        int8_t d = (int8_t)(up >> 3);
        if (beat ^ (k >= 3))
            d = -d;
        spr_setup(&spr[SPR_ENEMY + k], XRAM_IMG_ENEMY16 + (uint16_t)(chorus[k].frame + beat) * ENEMY16_FRAME_BYTES,
                  PAL_ADDR(chorus[k].pal), WH(16, 16), OPT4);
        place(k, (int16_t)(chorus[k].x + d), (int16_t)(138 - (up >> 4)));
    }
    /* A ship either side of the track, swinging out with the bass. */
    int16_t out = meter[BASS] >> 2;
    for (uint8_t k = 0; k < 2; k++) {
        int16_t x = k ? 268 + out : 28 - out;
        int16_t y = (int16_t)(86 + (((clock >> 4) + k) & 1));
        spr_setup(&spr[SPR_ENEMY + 6 + k], XRAM_IMG_PLAYER, PAL_ADDR(PAL_PLAYER), WH(24, 24), OPT4);
        place(6 + k, x, y);
        for (uint8_t f = 0; f < 2; f++) {
            uint8_t i = (uint8_t)(8 + k * 2 + f);
            spr_setup(&spr[SPR_ENEMY + i], XRAM_IMG_FLAME + ((clock >> 1) & 3) * FLAME_FRAME_BYTES, PAL_ADDR(PAL_PLAYER),
                      WH(8, 8), OPT4);
            place(i, (int16_t)(x + (f ? 11 : 4)), (int16_t)(y + 21));
        }
    }
}

__attribute__((noinline)) bool jukebox_update(void)
{
    uint8_t s = scr_update();
    if (s == SCR_OFF)
        return false;
    if (s == SCR_DARK)
        draw();
    if (s != SCR_ON || leaving)
        return true;
    clock++;
    if (in_pressed & (IN_B | IN_START)) {
        leaving = true;
        music_stop();
        spr_hide_all();
        scr_fade_out(1);
        return true;
    }
    uint8_t last = scr_pages - 1, n = jukebox_track;
    uint8_t next = n == last ? 0 : n + 1;
    if (in_pressed & IN_LEFT) {
        pick(n ? n - 1 : last);
    } else if (in_pressed & IN_RIGHT) {
        pick(next);
    } else if (in_pressed & (IN_FIRE & ~IN_B)) {
        playing = !playing;
        pick(n);
    } else if (playing && !music_playing()) {
        pick(next); /* played to its end */
    }
    listen();
    dance();
    return true;
}

#pragma clang section text="" rodata=""
