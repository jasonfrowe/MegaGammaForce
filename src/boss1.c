#include "boss.h"
#include "bosses.h"
#include "bullets.h"
#include "game.h"
#include "player.h"
#include "sfx.h"
#include "util.h"
#include "xram.h"
#include "gen/stage1.h"

/* An overlay: see overlay.ld. */
#pragma clang section text=".ovl1.text" rodata=".ovl1.rodata"

/*
 * Stage 1: GAMMA CORE. A fortress-ship of eight parts: the core, two
 * wings carrying two turrets each, and a belly cannon. Every third spell of
 * 256 frames it swoops down on the ship and back up, and kills on contact: go
 * round it, or through the gaps beside the core.
 */

enum
{
    BP_CANNON,
    BP_WING_L,
    BP_WING_R,
    BP_CORE,
    BP_TUR0,
    BP_TUR1,
    BP_TUR2,
    BP_TUR3,
    BP_N
};

#define IMG(name) (XRAM_BOSS + B1_##name)

static const part_t parts[BP_N] = {
    [BP_CANNON] = {0, 44, 32, 32, 12, 10, 150, 12, IMG(BOSS_CANNON), 0, PK_SPRITE, NO_PARENT, 2000},
    [BP_WING_L] = {-48, -4, 32, 64, 13, 28, 180, 15, IMG(BOSS_WING), 0, PK_SPRITE, NO_PARENT, 2000},
    [BP_WING_R] = {48, -4, 32, 64, 13, 28, 180, 15, IMG(BOSS_WING), MODE5_HFLIP, PK_SPRITE, NO_PARENT, 2000},
    [BP_CORE] = {0, 0, 64, 64, 17, 17, 450, 30, IMG(BOSS_CORE), 0, PK_SPRITE, NO_PARENT, 10000},
    [BP_TUR0] = {-48, -16, 16, 16, 7, 7, 60, 7, IMG(BOSS_TURRET), 0, PK_TURRET, BP_WING_L, 2000},
    [BP_TUR1] = {-48, 6, 16, 16, 7, 7, 60, 7, IMG(BOSS_TURRET), 0, PK_TURRET, BP_WING_L, 2000},
    [BP_TUR2] = {47, -16, 16, 16, 7, 7, 60, 7, IMG(BOSS_TURRET), 0, PK_TURRET, BP_WING_R, 2000},
    [BP_TUR3] = {47, 6, 16, 16, 7, 7, 60, 7, IMG(BOSS_TURRET), 0, PK_TURRET, BP_WING_R, 2000},
};

static uint8_t spin, spell, dive;
static uint8_t burst, burst_part; /* concentrated fire: steps left, one every 4 frames; and who fires */
static int16_t dive_x; /* pixels: where the ship was as the swoop began */

/* Half the swoop in pixels: the cannon, or its wreck, reaches the ship's row
 * at the bottom. */
#define DIVE 53
#define DIVE_X0 58 /* the nearest its middle goes to a side */

static void start(void)
{
    spin = spell = dive = burst = 0;
}

static bool enter(void)
{
    boss_y += 16;
    return boss_y >= Q4(66);
}

/*
 * Concentrated fire: twice a spell the part nearest the ship across flashes
 * for half a second, then fires six fast aimed shots, pink and blue in turn.
 * Not in a spell with a swoop: that is point-blank.
 */
#define BURST_FLASHES 8
#define BURST_SHOTS 6

static void concentrate(uint16_t t)
{
    if ((t & 127) == 96 && !dive) {
        uint8_t best = 255;
        for (uint8_t i = 0; i < BP_N; i++) {
            int16_t d = (int16_t)(part_px[i] - (pl_x >> 4));
            if (d < 0)
                d = (int16_t)-d;
            if (!part_dead[i] && d < best) {
                best = (uint8_t)d;
                burst_part = i;
                burst = BURST_FLASHES + BURST_SHOTS;
            }
        }
    }
    if (!burst || (t & 3))
        return;
    uint8_t i = burst_part;
    if (part_dead[i]) {
        burst = 0;
        return;
    }
    if (burst-- > BURST_SHOTS) {
        boss_flash(i);
        return;
    }
    /* From the end of a wing or the cannon, the middle of the rest. */
    int16_t x = part_px[i], y = (int16_t)(part_py[i] + (i == BP_WING_L || i == BP_WING_R ? 28 : i == BP_CANNON ? 14 : 0));
    bullet_fire(x, y, angle_to((pl_x >> 4) - x, (pl_y >> 4) - y), 38, (burst & 1) ? BK_PINK : BK_BLUE);
    if (burst == BURST_SHOTS - 1)
        sfx_enemy(SFX_ENEMY_FIRE, SFX_PRI_EVENT);
}

static void attack(void)
{
    if (pl_state != PL_ALIVE)
        return;
    uint16_t t = boss_t;
    int16_t px = pl_x >> 4, py = pl_y >> 4;
    concentrate(boss_fight_t);

    /* Turrets: aimed blue shots, staggered. */
    for (uint8_t i = BP_TUR0; i <= BP_TUR3; i++) {
        if (part_dead[i])
            continue;
        bool shoot = (uint8_t)(t + i * 17) % 64 == 0;
        if (!shoot && ((i ^ (uint8_t)t) & 3))
            continue; /* turns every fourth frame */
        uint8_t a = boss_aim(i);
        if (shoot)
            bullet_fire(part_px[i], part_py[i], a, 30, BK_BLUE);
    }
    /* Wings: pink fans, alternating sides. */
    if (!part_dead[BP_WING_L] && t % 100 == 0)
        bullet_fan(part_px[BP_WING_L], part_py[BP_WING_L] + 28, ANG_DOWN + 8, 28, BK_PINK, 5, 12);
    if (!part_dead[BP_WING_R] && t % 100 == 50)
        bullet_fan(part_px[BP_WING_R], part_py[BP_WING_R] + 28, ANG_DOWN - 8, 28, BK_PINK, 5, 12);
    /* Cannon: charges, then lobs big pink orbs. Absorb them with the sword! */
    if (!part_dead[BP_CANNON] && t % 180 == 0) {
        int16_t x = part_px[BP_CANNON], y = part_py[BP_CANNON] + 14;
        bullet_fan(x, y, angle_to(px - x, py - y), 22, BK_PINK_BIG, 3, 18);
        sfx_enemy(SFX_ENEMY_FIRE, SFX_PRI_EVENT);
    }
    /* Core: spirals once it is exposed, or once time drags on. */
    uint8_t wings = (uint8_t)(part_dead[BP_WING_L] + part_dead[BP_WING_R]);
    bool angry = part_hp[BP_CORE] < parts[BP_CORE].hp / 2;
    if (wings || t > 1500 || angry) {
        uint8_t rate = angry ? 4 : 6;
        int16_t x = part_px[BP_CORE], y = part_py[BP_CORE];
        if (t % rate == 0) {
            bullet_fire(x, y + 4, spin, 24, (t & 8) ? BK_PINK : BK_BLUE);
            bullet_fire(x, y + 4, (uint8_t)(spin + 128), 24, (t & 8) ? BK_BLUE : BK_PINK);
            if (wings == 2)
                bullet_fire(x, y + 4, (uint8_t)(spin + 64), 22, BK_PINK);
            spin += 11;
        }
        if (angry && t % 90 == 45)
            bullet_volley(x, y, (uint8_t)(t & 15), 20, BK_BLUE, BK_BLUE, 12, 21);
    }
}

static void fight(void)
{
    uint16_t t = boss_fight_t;
    boss_x = Q4(PF_W / 2) + (int16_t)(((int16_t)SIN8((uint8_t)(t >> 1)) * 20) >> 3);
    boss_y = Q4(66) + (int16_t)(((int16_t)SIN8((uint8_t)(t >> 2)) * 6) >> 3);
    /* Settled for the whole spell as it begins. */
    if ((uint8_t)t == 0) {
        if (++spell > 3)
            spell = 1;
        dive = spell < 3 ? 0 : DIVE;
        if (dive) {
            sfx_enemy(SFX_WARNING, SFX_PRI_EVENT);
            dive_x = pl_x >> 4;
            if (dive_x < DIVE_X0)
                dive_x = DIVE_X0;
            if (dive_x > PF_W - DIVE_X0)
                dive_x = PF_W - DIVE_X0;
        }
    }
    if (dive) {
        /* Over to the ship's column as it comes down, and back as it goes up. */
        int16_t k = (int16_t)(127 - COS8((uint8_t)t));
        boss_x += (int16_t)(((dive_x - (boss_x >> 4)) * k) >> 4);
        boss_y += (int16_t)((k * dive) >> 3);
    }
    attack();
}

static void frame(uint8_t i, mode5_csprite_t *s)
{
    if (i == BP_CANNON)
        s->xram_sprite_ptr = IMG(BOSS_CANNON) +
                             ((!part_dead[i] && boss_t % 180 > 140 && (boss_t & 8)) ? B1_BOSS_CANNON_FRAME_BYTES : 0);
}

const boss_def_t boss1 = {
    .portrait = IMG(PORTRAIT),
    .core_label = "CORE",
    .parts = parts,
    .n = BP_N,
    .core = BP_CORE,
    .time_limit = BOSS_TIME,
    .solid = SOLID_ART,
    .start = start,
    .enter = enter,
    .fight = fight,
    .frame = frame,
};
