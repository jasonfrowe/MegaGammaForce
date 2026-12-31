#include <fcntl.h>
#include <rp6502.h>
#include <string.h>
#include <unistd.h>
#include "game.h"
#include "hiscore.h"
#include "hud.h"
#include "input.h"
#include "music.h"
#include "screen.h"
#include "sfx.h"

#define LETTERS 27 /* A-Z, and a space */
#define SHOW 300   /* frames a table shows; after a game, twice that */
#define HISCORE_FILE "SAVE:megagammaforce.hi"

#define SLOW __attribute__((section(".bss.scr")))

SLOW hs_entry_t hs_table[HS_TABLES][HS_ENTRIES];

/*
 * The text is in the 8x16 font here, below the picture: rows of 16 pixels,
 * half a row down.
 *   6     the table's name
 *   7-11  its entries
 *   12-13 what to do
 */
#define ROW0 7
#define PLACE_COL 9
#define NAME_COL 14
#define SCORE_COL 23

static SLOW uint8_t shown;   /* the table on the screen */
static SLOW uint8_t entry;   /* whose initials are going in, or NONE */
static SLOW uint8_t cursor, repeat;
static SLOW bool attract, leaving;
static SLOW uint16_t timer;
static uint8_t last_name[HS_INITIALS]; /* the next entry starts from these */
#define NONE 0xFF
#define IN_FORWARD (IN_UP | IN_RIGHT)
#define IN_DIRS (IN_FORWARD | IN_DOWN | IN_LEFT)

/* Where a score goes in a table, the rest moving down; or NONE. Each of the
 * two overlays has it. */
static inline __attribute__((always_inline)) uint8_t insert(uint8_t t, const uint8_t *score, const uint8_t *name)
{
    for (uint8_t e = 0; e < HS_ENTRIES; e++) {
        hs_entry_t *at = &hs_table[t][e];
        if (memcmp(score, at->score, SCORE_DIGITS) <= 0)
            continue;
        for (uint8_t k = HS_ENTRIES - 1; k > e; k--)
            hs_table[t][k] = hs_table[t][k - 1];
        memcpy(at->score, score, SCORE_DIGITS);
        memcpy(at->name, name, HS_INITIALS);
        return e;
    }
    return NONE;
}

/* The file: a mark, then the tables. The mark's first byte is no digit. */
#define MARK {'M', 'G', 'F', '2'}

/* What only the start of the program needs has an overlay of its own. */
#pragma clang section text=".ovlB.text" rodata=".ovlB.rodata"

#define NAME(a, b, c) {(a) - 'A', (b) - 'A', (c) - 'A'}
static const hs_entry_t defaults[HS_ENTRIES] = {
    {{0, 1, 0, 0, 0, 0, 0}, NAME('M', 'A', 'Y')},
    {{0, 0, 8, 0, 0, 0, 0}, NAME('N', 'A', 'T')},
    {{0, 0, 6, 0, 0, 0, 0}, NAME('E', 'D', 'C')},
    {{0, 0, 4, 0, 0, 0, 0}, NAME('S', 'O', 'L')},
    {{0, 0, 2, 0, 0, 0, 0}, NAME('G', 'F', 'X')},
};
static const uint8_t you[HS_INITIALS] = NAME('Y', 'O', 'U');

static const char mark[4] = MARK;

static bool good(const uint8_t *b, uint8_t n, uint8_t limit)
{
    while (n--)
        if (*b++ >= limit)
            return false;
    return true;
}

/* Before the tables there was one score for each, less for older files:
 * EXPERT's, the rush's, NORMAL's and TEDDY BEAR's, 50,000 if never beaten. */
static void import(int fd, const char *first)
{
    static const uint8_t to[HS_TABLES] = {DIFF_EXPERT, HS_RUSH, DIFF_NORMAL, DIFF_TEDDY};
    static const uint8_t unbeaten[SCORE_DIGITS] = {0, 0, 5};
    uint8_t d[SCORE_DIGITS];
    memcpy(d, first, sizeof(mark));
    uint8_t have = sizeof(mark);
    for (uint8_t k = 0; k < HS_TABLES; k++) {
        if (read(fd, d + have, (size_t)(SCORE_DIGITS - have)) != SCORE_DIGITS - have)
            return;
        have = 0;
        if (good(d, SCORE_DIGITS, 10) && memcmp(d, unbeaten, SCORE_DIGITS))
            insert(to[k], d, you);
    }
}

__attribute__((noinline)) void hiscore_load(void)
{
    char first[sizeof(mark)];
    for (uint8_t t = 0; t < HS_TABLES; t++)
        memcpy(hs_table[t], defaults, sizeof(defaults));
    int fd = open(HISCORE_FILE, O_RDONLY);
    if (fd < 0)
        return;
    if (read(fd, first, sizeof(first)) == sizeof(first)) {
        if (memcmp(first, mark, sizeof(mark))) {
            import(fd, first);
        } else {
            hs_entry_t row[HS_ENTRIES];
            for (uint8_t t = 0; t < HS_TABLES; t++) {
                bool ok = read(fd, row, sizeof(row)) == sizeof(row);
                for (uint8_t e = 0; ok && e < HS_ENTRIES; e++)
                    ok = good(row[e].score, SCORE_DIGITS, 10) && good(row[e].name, HS_INITIALS, LETTERS);
                if (ok)
                    memcpy(hs_table[t], row, sizeof(row));
            }
        }
    }
    close(fd);
}

#pragma clang section text=".ovlH.text" rodata=".ovlH.rodata"

static void save(void)
{
    int fd = open(HISCORE_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0)
        return;
    static const char mark[4] = MARK;
    write(fd, mark, sizeof(mark));
    write(fd, hs_table, sizeof(hs_table));
    close(fd);
}

static void put_letter(uint8_t i, bool blank)
{
    uint8_t n = hs_table[shown][entry].name[i];
    hud_fill((uint8_t)(NAME_COL + i), ROW0 + entry, 1, (uint8_t)(blank ? '_' : n < 26 ? 'A' + n : ' '), HC_YELLOW, HC_CLEAR);
}

static void put_table(void)
{
    static const char names[HS_TABLES][12] = {"EXPERT", "NORMAL", "TEDDY BEAR", "BOSS RUSH"};
    scr_center(6, names[shown], HC_CYAN);
    for (uint8_t e = 0; e < HS_ENTRIES; e++) {
        const hs_entry_t *h = &hs_table[shown][e];
        uint8_t row = ROW0 + e, fg = e == entry ? HC_YELLOW : HC_WHITE;
        char s[SCORE_DIGITS + 1];
        scr_clear(row, 1);
        hud_fill(PLACE_COL, row, 1, (uint8_t)('1' + e), HC_ORANGE, HC_CLEAR);
        for (uint8_t i = 0; i < HS_INITIALS; i++)
            s[i] = (char)(h->name[i] < 26 ? 'A' + h->name[i] : ' ');
        s[HS_INITIALS] = 0;
        scr_text(NAME_COL, row, s, fg);
        /* No zeros in front. */
        bool lead = true;
        for (uint8_t i = 0; i < SCORE_DIGITS; i++) {
            uint8_t d = h->score[i];
            if (d || i == SCORE_DIGITS - 1)
                lead = false;
            s[i] = (char)(lead ? ' ' : '0' + d);
        }
        s[SCORE_DIGITS] = 0;
        scr_text(SCORE_COL, row, s, fg);
    }
}

static void begin(uint8_t t)
{
    static const char file[] = "ROM:hiscores.bin", tune[] = "ROM:Title.vgm";
    shown = t;
    leaving = false;
    timer = 0;
    scr_open(file, 2);
    /* The tall font. hud_init(), in scr_close(), puts the other back. */
    xram0_poke16(XRAM_HUD_CONFIG + offsetof(mode1_config_t, y_pos_px), 8);
    xram0_poke16(XRAM_HUD_CONFIG + offsetof(mode1_config_t, height_chars), 14);
    xreg_vga_mode1(MODE1_4BPP | MODE1_8X16, XRAM_HUD_CONFIG, 2, 0, 0);
    music_play(tune);
}

/* Whether this game's score is one for the table */
__attribute__((noinline)) bool hiscore_worthy(uint8_t t)
{
    return memcmp(score_d, hs_table[t][HS_ENTRIES - 1].score, SCORE_DIGITS) > 0;
}

__attribute__((noinline)) void hiscore_enter(uint8_t t)
{
    attract = false;
    cursor = 0;
    repeat = 1;
    entry = insert(t, score_d, last_name);
    if (entry != NONE)
        save(); /* in case the power goes before the initials are in */
    begin(t);
}

__attribute__((noinline)) void hiscore_attract(void)
{
    attract = true;
    entry = NONE;
    begin(0);
}

/* Every direction goes through the letters, repeating while held: up and
 * right forward, down and left back. Only a button enters one or goes back,
 * so a nudge of the stick can't. False when all the initials are in. */
static bool initials(void)
{
    uint8_t *n = &hs_table[shown][entry].name[cursor];
    if (in_held & IN_DIRS) {
        bool press = (in_pressed & IN_DIRS) != 0;
        if (press)
            repeat = 1;
        if (--repeat == 0) {
            repeat = press ? 20 : 6;
            if (in_held & IN_FORWARD)
                *n = *n + 1 < LETTERS ? *n + 1 : 0;
            else
                *n = *n ? *n - 1 : LETTERS - 1;
            timer = 0;
        }
    } else {
        repeat = 1;
    }
    if ((timer & 15) == 0) /* it blinks */
        put_letter(cursor, (timer & 16) != 0);
    timer++;

    if (in_pressed & IN_BACK) {
        if (cursor) {
            put_letter(cursor, false);
            cursor--;
            timer = 0;
        }
    } else if (in_pressed & (IN_START | IN_OK)) {
        put_letter(cursor, false);
        sfx_play(SFX_LOCK, SFX_PRI_EVENT);
        timer = 0;
        return ++cursor < HS_INITIALS;
    }
    return true;
}

__attribute__((noinline)) bool hiscore_update(void)
{
    static const char t_new[] = "NEW HIGH SCORE!";
    static const char t_help[] = "ARROWS: LETTER  A/Z: NEXT  B/ESC: BACK";
    static const char t_top[] = "THE GAMMA FORCE // TOP PILOTS";
    uint8_t s = scr_update();
    if (s == SCR_OFF)
        return false;
    if (s == SCR_DARK) {
        put_table();
        if (entry != NONE) {
            scr_center(12, t_new, HC_PINK);
            scr_center(13, t_help, HC_GRAY);
        } else {
            scr_center(13, t_top, HC_GRAY);
        }
    }
    if (s != SCR_ON || leaving)
        return true;
    if (entry != NONE) {
        if (!initials()) {
            memcpy(last_name, hs_table[shown][entry].name, HS_INITIALS);
            save();
            entry = NONE;
            timer = 0;
            scr_clear(12, 1);
            scr_center(13, t_top, HC_GRAY);
            sfx_play(SFX_LEVELUP, SFX_PRI_TOP);
        }
        return true;
    }
    if (!(in_pressed & (IN_START | IN_FIRE))) {
        if (++timer < (attract ? SHOW : 2 * SHOW))
            return true;
        if (attract && ++shown < HS_TABLES) {
            timer = 0;
            put_table();
            return true;
        }
    }
    leaving = true;
    scr_fade_out(1);
    return true;
}

#pragma clang section text="" rodata=""
