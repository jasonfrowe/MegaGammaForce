#include "boss.h"
#include "bosses.h"
#include "bullets.h"
#include "game.h"
#include "sfx.h"
#include "stage.h"
#include "player.h"
#include "util.h"
#include "xram.h"
#include "gen/stage9.h"

/* An overlay: see overlay.ld. */
#pragma clang section text=".ovl9.text" rodata=".ovl9.rodata"

/*
 * Stage 9: GAMMA PRIME, the last boss. The Gamma Core's true form, a
 * sunburst fortress feeding on the Sun: gold plating on plane 1's tile
 * layer with light running down its spine, three prisms orbiting it, ring
 * cannons either side, a beam emitter below and the core at its heart. The
 * core is sealed, and only the Hyper Sword can break the two nodes atop it.
 * Its phases:
 *   0  the core is sealed; both nodes live
 *   1  a node broken: the core opens, and the other node is sealed
 *   2  the core at half: it seals again, the prisms grow back, and the
 *      other node can be broken
 *   3  both broken: the core opens for good, and pours out its light
 * Every so often it dives at the ship. The prisms' and the emitter's shots are
 * pink, for the sword to soak up, toward the Hyper; the turrets' are blue; and
 * the rings of the core and the cannons are both.
 */

enum
{
    BP_NODE_L,
    BP_NODE_R,
    BP_TUR2,
    BP_TUR3,
    BP_PRISM0,
    BP_PRISM1,
    BP_PRISM2,
    BP_CANNON_L,
    BP_CANNON_R,
    BP_EMITTER,
    BP_CORE,
    BP_N
};

/* The beam does 2 every 4 frames, for 150 frames: over half of one Hyper
 * Sword, held under a node, breaks it. */
#define NODE_HP 40
#define CORE_HP 700

#define IMG(name) (XRAM_BOSS + B9_##name)
#define AT(name) S9_##name##_OX, S9_##name##_OY
#define NODE_IMG (XRAM_BANK + S9_BOSS_NODE) /* in the stage's file: the boss's is full */
/* PK_TURRET: gone once destroyed (its crater shows); its frame is frame()'s. */
#define NODE(n) {AT(n), 16, 16, 7, 7, NODE_HP, 9, NODE_IMG, 0, PK_TURRET, NO_PARENT, 5000, PART_HYPER}
#define TUR(n) {AT(TUR##n), 16, 16, 7, 7, 80, 5, IMG(BOSS_TURRET), 0, PK_TURRET, NO_PARENT, 1000}
#define PRISM {0, 0, 32, 32, 10, 10, 80, 4, IMG(BOSS_PRISM), 0, PK_SPRITE, NO_PARENT, 2500, PART_LOOSE}
#define CANNON(n) {AT(n), 32, 32, 12, 12, 220, 10, IMG(BOSS_CANNON), 0, PK_TURRET, NO_PARENT, 4000}

static const part_t parts[BP_N] = {
    NODE(TUR0), NODE(TUR1),
    TUR(2), TUR(3),
    PRISM, PRISM, PRISM,
    CANNON(CANNON_L), CANNON(CANNON_R),
    [BP_EMITTER] = {AT(EMITTER), 32, 32, 11, 13, 220, 14, IMG(BOSS_EMITTER), 0, PK_SPRITE, NO_PARENT, 5000},
    [BP_CORE] = {AT(CORE), 32, 32, 12, 12, CORE_HP, 26, IMG(BOSS_CORE), 0, PK_SPRITE, NO_PARENT, 20000},
};

#define SOCK(name) {S9_##name##_COL, S9_##name##_ROW}
static const uint8_t socket[BP_N][2] = {
    SOCK(TUR0), SOCK(TUR1), SOCK(TUR2), SOCK(TUR3),
    {NO_SOCKET}, {NO_SOCKET}, {NO_SOCKET}, /* the prisms orbit outside */
    SOCK(CANNON_L), SOCK(CANNON_R), SOCK(EMITTER), SOCK(CORE),
};

static const hull_t hull = {
    .map = XRAM_BOSS + B9_HULL_MAP,
    .tiles = XRAM_BOSS + B9_HULL_TILES,
    .w = S9_HULL_W,
    .h = S9_HULL_H,
    .socket = socket,
    .crater = S9_T_CRATER,
    .crater_big = S9_T_CRATER_BIG0,
};

static const motion_t motion = {
    .enter_speed = 10,
    .y = 78,
    .amp_x = 16,
    .amp_y = 10,
    .rate_x = 2,
    .rate_y = 2,
    .orbit_first = BP_PRISM0,
    .orbit_n = 3,
    .orbit_rx = 92,
    .orbit_ry = 78,
};

#define BEAM_PERIOD 150
#define BEAM 7 /* its place in patterns */
#define CHARGE 40 /* frames the emitter glows first */

static const pattern_t patterns[] = {
    /* part, kind, bullet, speed, period, phase, count, step, when, arg */
    {BP_TUR2, PT_AIM, BK_BLUE, 28, 84, 0, 1, 0, WHEN_ALWAYS, 0},
    {BP_TUR3, PT_AIM, BK_BLUE, 28, 84, 42, 1, 0, WHEN_ALWAYS, 0},
    {BP_PRISM0, PT_AIM, BK_PINK, 26, 160, 0, 3, 12, WHEN_ALWAYS, 0},
    {BP_PRISM1, PT_AIM, BK_PINK, 26, 160, 53, 3, 12, WHEN_ALWAYS, 0},
    {BP_PRISM2, PT_AIM, BK_PINK, 26, 160, 107, 3, 12, WHEN_ALWAYS, 0},
    {BP_CANNON_L, PT_MIXED, BK_PINK, 20, 130, 30, 8, 7, WHEN_ALWAYS, 0},
    {BP_CANNON_R, PT_MIXED, BK_BLUE, 20, 130, 95, 8, 7, WHEN_ALWAYS, 0},
    /* The emitter glows, then fires three quick fans of needles straight down. */
    {BP_EMITTER, PT_DOWN, BK_NEEDLE, 52, BEAM_PERIOD, CHARGE, 7, 8, WHEN_ALWAYS, 0},
    {BP_EMITTER, PT_DOWN, BK_NEEDLE, 52, BEAM_PERIOD, CHARGE + 6, 6, 8, WHEN_ALWAYS, 0},
    {BP_EMITTER, PT_DOWN, BK_NEEDLE, 52, BEAM_PERIOD, CHARGE + 12, 7, 8, WHEN_ALWAYS, 0},
    /* The core's rings never stop, and are half pink, so there is always some
     * for the sword... */
    {BP_CORE, PT_MIXED, BK_PINK, 20, 64, 20, 12, 7, WHEN_ALWAYS, 0},
    /* ...with a fan at the ship once the emitter's needles are gone, or the
     * Hyper Sword would take minutes to charge. */
    {BP_CORE, PT_AIM, BK_PINK, 26, 64, 52, 5, 10, WHEN_DEAD, BP_EMITTER},
    {BP_CORE, PT_RING, BK_BLUE_BIG, 16, 170, 85, 10, 10, WHEN_OPEN, 0},
    /* ...and open for good, it pours its light out at the ship. */
    {BP_CORE, PT_SPRAY, 0, 22, 8, 0, 2, 0, WHEN_WILD, 0},
};

volatile uint8_t prime_phase; /* volatile for test scripts */
static uint8_t spell; /* of 256 frames: it dives in every third */
static bool greeted;

static void start(void)
{
    prime_phase = 0;
    spell = 0;
    greeted = false;
    part_shut[BP_CORE] = true;
}

/* true if it changed: writing the message is work enough for a frame, and
 * the fight waits for the next. */
static bool phases(void)
{
    uint8_t live = (uint8_t)(!part_dead[BP_NODE_L] + !part_dead[BP_NODE_R]);
    if (!greeted) {
        greeted = true;
        stage_message("ONLY THE HYPER SWORD", "CAN BREAK ITS NODES", 180);
        return true;
    }
    switch (prime_phase) {
    case 0:
        if (live == 2)
            return false;
        part_shut[BP_CORE] = false;
        part_shut[BP_NODE_L] = part_shut[BP_NODE_R] = true;
        stage_message(0, "ITS CORE IS OPEN", 120);
        break;
    case 1:
        if (part_hp[BP_CORE] >= CORE_HP / 2)
            return false;
        part_shut[BP_CORE] = true;
        part_shut[BP_NODE_L] = part_shut[BP_NODE_R] = false;
        for (uint8_t i = BP_PRISM0; i <= BP_PRISM2; i++)
            boss_regrow(i);
        sfx_enemy(SFX_WARNING, SFX_PRI_TOP);
        if (live)
            stage_message("IT SEALS AGAIN", "BREAK THE OTHER NODE", 150);
        break;
    case 2:
        if (live)
            return false;
        part_shut[BP_CORE] = false;
        stage_message(0, "ITS CORE IS OPEN", 120);
        break;
    default:
        return false;
    }
    prime_phase++;
    return true;
}

static void fight(void)
{
    uint8_t t = (uint8_t)boss_fight_t;
    if (t == 0 && ++spell > 3)
        spell = 1;
    if (phases())
        return;
    boss_script_fight();
    /* The dive: down 52 pixels and back up. The hull stops short of the foot
     * of the screen. */
    if (spell == 3)
        boss_y += (int16_t)(((127 - COS8(t)) * 26) >> 3);
}

static void frame(uint8_t i, mode5_csprite_t *s)
{
    if (part_dead[i])
        return;
    if (i <= BP_NODE_R) /* sealed, or live and blinking */
        s->xram_sprite_ptr = NODE_IMG + (part_shut[i] ? 0 : 1 + ((boss_t >> 3) & 1)) * S9_BOSS_NODE_FRAME_BYTES;
    else if (i >= BP_PRISM0 && i <= BP_PRISM2)
        s->xram_sprite_ptr = IMG(BOSS_PRISM) + (((boss_t >> 3) + i) & 1) * B9_BOSS_PRISM_FRAME_BYTES;
    else if (i == BP_EMITTER) /* glowing as the beam charges */
        s->xram_sprite_ptr = IMG(BOSS_EMITTER) +
                             (boss_fighting() && boss_due(BEAM) <= CHARGE && (boss_t & 4)) * B9_BOSS_EMITTER_FRAME_BYTES;
    else if (i == BP_CORE)
        s->xram_sprite_ptr = IMG(BOSS_CORE) + (part_shut[i] ? 2 : (boss_t >> 3) & 1) * B9_BOSS_CORE_FRAME_BYTES;
}

const boss_def_t boss9 = {
    .portrait = IMG(PORTRAIT),
    .core_label = "GAMMA",
    .parts = parts,
    .n = BP_N,
    .core = BP_CORE,
    .time_limit = BOSS_TIME,
    .start = start,
    .fight = fight,
    .solid = SOLID_ART,
    .bullet_cap = 36,
    .frame = frame,
    .motion = &motion,
    .patterns = patterns,
    .n_patterns = sizeof(patterns) / sizeof(patterns[0]),
    .hull = &hull,
};
