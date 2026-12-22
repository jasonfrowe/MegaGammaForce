#include "bg.h"
#include "game.h"
#include "sprites.h"
#include "stage.h"
#include "util.h"
#include "weather.h"
#include "gen/stage5.h"

/* In stage 5's overlay, with its boss: see overlay.ld. */
#pragma clang section text=".ovl5.text" rodata=".ovl5.rodata"

/* The ship flies at 32 (24 firing, 18 with the sword out). */
#define WIND 6
#define WIND_GUST 12

/* A gust in the last GUST frames of every CYCLE. */
#define CYCLE 192
#define GUST 60

/* Clumps of three or four streaks, in the sprites that the stage's boss
 * leaves over (it has 10 parts): over it, and under all else that flies. */
#define FLAKES 6
#define SPR_SNOW (SPR_BOSS + SPR_BOSS_N - FLAKES)
#define SIZE 32

bool weather_storm;
uint8_t weather_wind;
static bool flying[FLAKES];
static uint8_t clock, pale;

void weather_reset(void)
{
    weather_storm = false;
    weather_wind = 0;
    clock = pale = 0;
    for (uint8_t k = 0; k < FLAKES; k++)
        flying[k] = false; /* reset_world() hid the sprites */
    bg_pale(0);
}

/* Two stretches of the stage, in pixels scrolled, or the boss's own. */
static bool blowing(void)
{
    if (stage_phase == SP_BOSS)
        return weather_storm;
    uint16_t d = bg_distance;
    return stage_phase == SP_WAVES && ((d >= 1280 && d < 1792) || (d >= 2304 && d < 2816));
}

void weather_update(void)
{
    bool storm = blowing(), gust = false;
    if (storm) {
        if (++clock >= CYCLE)
            clock = 0;
        gust = clock >= CYCLE - GUST;
    } else {
        clock = 0;
    }

    /* The wind and the light change over a few frames, not at once. */
    uint8_t want = storm ? (gust ? WIND_GUST : WIND) : 0;
    if (frame_count & 1) {
        if (weather_wind < want)
            weather_wind++;
        else if (weather_wind > want)
            weather_wind--;
    }
    if ((frame_count & 3) == 0) {
        want = gust ? BG_PALEST : 0;
        if (pale != want) {
            pale += pale < want ? 1 : -1;
            bg_pale(pale);
        }
    }

    /* The snow. A clump that leaves comes back in from the right or the top;
     * they start one at a time, and when it is over fly on out. */
    bool fresh = storm && (frame_count & 7) == 0;
    uint8_t vx = gust ? 9 : 6;
    mode5_csprite_t *s = &spr[SPR_SNOW];
    for (uint8_t k = 0; k < FLAKES; k++, s++) {
        if (!flying[k]) {
            if (!fresh)
                continue;
            fresh = false;
            flying[k] = true;
            spr_setup(s, XRAM_BANK + S5_SNOW + (k & 1) * S5_SNOW_FRAME_BYTES, PAL_ADDR(PAL_SHOTS), WH(SIZE, SIZE), OPT4);
        } else {
            s->x_pos_px -= vx;
            s->y_pos_px += 3 + (k & 1);
            if (s->y_pos_px < PF_H && s->x_pos_px > PF_X - SIZE)
                continue;
            if (!storm) {
                flying[k] = false;
                spr_hide(s);
                continue;
            }
        }
        uint8_t r = rng8();
        if (r & 1) {
            s->x_pos_px = PF_X + PF_W - 1;
            s->y_pos_px = (int16_t)r - SIZE;
        } else {
            s->x_pos_px = PF_X + 32 + (r >> 1) + (r >> 2);
            s->y_pos_px = 1 - SIZE;
        }
    }
}
