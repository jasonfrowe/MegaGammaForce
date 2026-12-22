#ifndef STAGE_H
#define STAGE_H

#include <stdbool.h>
#include <stdint.h>

enum
{
    SP_INTRO,
    SP_WAVES,
    SP_WARNING,
    SP_BOSS,
    SP_CLEAR,
    SP_RUSH, /* between the bosses of a boss rush */
};

/* A group of enemies: count of them, gap frames apart, each dx further
 * across. Waves and ground units are written by tools/art (waves.py,
 * stages.py) and read from the stage's ROM file, packed as below. */
typedef struct
{
    uint16_t at; /* scroll distance in pixels */
    uint8_t type;
    uint8_t color;
    uint8_t x;
    int8_t dx;
    uint8_t count;
    uint8_t gap;
    uint8_t param;
} wave_t;
_Static_assert(sizeof(wave_t) == 9, "wave_t must match gen_art.py's script_blob()");

/* A ground unit placed on the map: y is its center measured up from the
 * bottom of the map, and it spawns as that row scrolls onto the screen. */
typedef struct
{
    uint16_t y;
    uint8_t x;
    uint8_t type;
    uint8_t color;
    uint8_t param;
} ground_t;
_Static_assert(sizeof(ground_t) == 6, "ground_t must match gen_art.py's script_blob()");

#define WAVES_MAX 48
#define GROUND_MAX 64

typedef struct boss_def boss_def_t;

typedef struct
{
    const char *bank, *boss_bank; /* ROM files, see stage_load() */
    const char *name, *title, *warning;
    const char *music, *boss_music;
    uint8_t speed;  /* ground scroll, pixels per frame in 1/256 */
    uint8_t gspr_n; /* ground sprites this stage shows, up to GSPR_MAX */
    /* Ground (plane 0): offsets in the bank, rows in the map. */
    uint16_t tiles, map, map_rows, loop_rows;
    /* Parallax sky (plane 1), or sky_rows 0 for none. It scrolls
     * sky_speed / 4 times as fast as the ground, and stops at its top row. */
    uint16_t sky_tiles, sky_map, sky_rows;
    uint8_t sky_speed;
    /* Solid towers: the offset of a 16-bit mask per sky row, top row first,
     * bit c set where column c is clear; or 0 for nothing solid. */
    uint16_t sky_clear;
    /* And finer, for the ship: 16 bits per sky tile id, a 4 x 4 grid of
     * 4-pixel cells, set where the tile is filled in. */
    uint16_t sky_fine;
    /* Flares: sky tiles from flare_a on (group B from flare_b), which
     * erupt in turn and are fatal to fly through then; 0 for none. */
    uint8_t flare_a, flare_b;
    /* Ground palette entries fade_first.. (fade_n of them, 0 for none) dim
     * toward black as the scroll goes from fade_from to fade_to pixels. */
    uint8_t fade_first, fade_n;
    uint16_t fade_from, fade_to;
    const boss_def_t *boss;
    /* A boss rush before the stage's own boss: these stages' bosses
     * (0-based), one after another; then final_warning and the boss. */
    const uint8_t *rush;
    uint8_t rush_n;
    const char *final_warning;
} stage_def_t;

extern uint8_t stage_phase;
extern uint8_t stage_num;           /* 0-based */
extern const stage_def_t *stage;    /* stage_defs[stage_num] */
extern volatile uint8_t stages_done; /* finished since the game began, wherever it began */
extern volatile uint8_t first_stage; /* where a new game starts, for testing;
                                     * STAGE_COUNT for the boss rush */
/* The boss rush, chosen on the title screen: every stage, but straight
 * to its boss, and stage 9 without its own rush. */
extern bool stage_boss_rush;

/* Make stage n current and load its files, behind a black curtain. */
void stage_load(uint8_t n);
/* Load stage n's boss into XRAM_BOSS, palettes and all. */
void boss_bank_load(uint8_t n);
/* Bring in overlay n (overlay.ld), over whichever was there. */
void overlay_load(uint8_t n);
bool stage_is_last(void);
const char *stage_title(uint8_t n);
void stage_reset(void);
/* Runs the script for this frame; scroll is the pixels scrolled. */
void stage_update(uint8_t scroll);
void stage_chain_popup(uint16_t bonus);
/* Send in a wave now: a boss's reinforcements. Its fields must stay put. */
void stage_escort(const wave_t *w);
/* Big centered message in the playfield for a time; NULL clears it. */
void stage_message(const char *line1, const char *line2, uint8_t frames);

#endif
