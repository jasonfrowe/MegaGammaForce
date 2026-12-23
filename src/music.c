#include <rp6502.h>
#include <stddef.h>
#include <string.h>
#include "music.h"
#include "opl.h"
#include "vgm.h"
#include "xram.h"

/* Adapted from RPDemo's music.c. */

static vgm_player_t player;
static char current[20]; /* the track's path; a copy, as an overlay may hold it */
static bool once; /* stop at the end instead of looping */

void music_init(void)
{
    memset(&player, 0, sizeof(player));
    player.fd = -1;
    xreg_ria_opl(XRAM_OPL);
    opl_init();
}

void music_stop(void)
{
    if (player.fd >= 0)
        vgm_close(&player);
    player.fd = -1;
    current[0] = 0;
    for (uint8_t ch = 0; ch < 9; ch++) /* key off */
        opl_write((uint8_t)(0xB0 + ch), 0);
}

void music_play(const char *path)
{
    if (path && strcmp(path, current) == 0)
        return;
    music_stop();
    once = false;
    if (!path)
        return;
    if (vgm_open(&player, path))
        strcpy(current, path);
}

void music_play_once(const char *path)
{
    music_play(path);
    once = true;
    player.loop_enabled = false;
}

bool music_playing(void)
{
    return player.fd >= 0;
}

void music_update(void)
{
    bool ended = false;
    if (player.fd < 0)
        return;
    vgm_update(&player, 735u, &ended);
    if (ended && (once || !vgm_restart(&player)))
        music_stop();
}
