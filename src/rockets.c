#include "bg.h"
#include "boss.h"
#include "game.h"
#include "player.h"
#include "rockets.h"
#include "sfx.h"
#include "sprites.h"
#include "stage.h"
#include "targets.h"
#include "gen/stage7.h"

/* In stage 7's overlay, with its boss: see overlay.ld. */
#pragma clang section text=".ovl7.text" rodata=".ovl7.rodata"

#define FIRST 512       /* pixels scrolled before the first */
#define EVERY 160       /* frames between launches: longer than one lasts... */
#define EVERY_BOSS 250  /* ...and in the boss fight */
#define WAIT 48         /* frames of warning */
#define NOSE 12         /* pixels of it that show meanwhile */
#define RISE 40         /* Q4 pixels a frame */

/* The last of the boss's sprites, as the stage's boss has 10 parts. */
#define SPR_ROCKET (SPR_BOSS + SPR_BOSS_N - 1)

enum
{
    RK_NONE,
    RK_WAIT,
    RK_RISE,
};

/* One at a time: it is gone before the next is due. */
static uint8_t state, wait, timer;
static int16_t rx, ry; /* its middle's x and its nose's y (Q4), game space */

void rockets_reset(void)
{
    state = RK_NONE; /* reset_world() hid the sprite */
    timer = 0;
}

static void launch(void)
{
    state = RK_WAIT;
    wait = WAIT;
    rx = pl_x >> 4; /* the ship keeps 10 pixels off the sides */
    ry = Q4(PF_H - NOSE);
    sfx_enemy(SFX_HISS, SFX_PRI_EVENT);
}

void rockets_update(void)
{
    bool fight = stage_phase == SP_BOSS && boss_fighting();
    if (fight || (stage_phase == SP_WAVES && bg_distance >= FIRST)) {
        if (++timer >= (fight ? EVERY_BOSS : EVERY)) {
            timer = 0;
            if (pl_state == PL_ALIVE && state == RK_NONE)
                launch();
        }
    }
    if (state == RK_NONE)
        return;

    mode5_csprite_t *s = &spr[SPR_ROCKET];
    uint8_t pal = PAL_ENEMY_RED;
    int16_t y = ry >> 4;
    if (state == RK_WAIT) {
        if (wait & 4)
            pal = PAL_ENEMY_YELLOW;
        if (--wait == 0)
            state = RK_RISE;
    } else {
        ry -= RISE;
        y = ry >> 4;
        if (y <= -S7_ROCKET_H) {
            state = RK_NONE;
            spr_hide(s);
            return;
        }
        uint8_t t = tgt_n;
        tgt_add(rx, y + 13, 5, 13, TGT_NONE);
        if (tgt_n != t)
            tgt_shut[t] = true; /* nothing homes on it */
        int16_t dx = (pl_x >> 4) - rx, dy = (pl_y >> 4) - y;
        if (dx > -8 && dx < 8 && dy > -4 && dy < 28)
            player_hit();
    }
    spr_setup(s, XRAM_BANK + S7_ROCKET, PAL_ADDR(pal), WH(S7_ROCKET_W, S7_ROCKET_H), OPT4);
    s->x_pos_px = PF_X + rx - S7_ROCKET_W / 2;
    s->y_pos_px = y;
}
