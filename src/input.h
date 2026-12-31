#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

/*
 * Controls. A, B and C are the three guns; holding two of them combines
 * them. In code they're A, B and C whatever the gamepad calls them.
 *
 *                   Keyboard        Gamepad (Xbox names)
 * Move              WASD / arrows   d-pad / left stick
 * A   Vulcan        Z or J          A
 * B   Homing        X or K          B
 * C   Spread        C or L          RB
 * A+B Homing Plasma V               LB, or A+B
 * A+C Wide Shot     (Z+C)           Y, or A+RB
 * B+C Homing Missile B              X, or B+RB
 * Radiant Sword     Space           RT
 * Hyper Sword       Z+X+C           LT
 * Start / pause     Enter, P, Esc   Menu (Start)
 * On the menus: choose  Enter, Z    A
 *               back    Esc         B
 */

#define IN_UP 0x0001
#define IN_DOWN 0x0002
#define IN_LEFT 0x0004
#define IN_RIGHT 0x0008
#define IN_A 0x0010
#define IN_B 0x0020
#define IN_C 0x0040
#define IN_START 0x0080
#define IN_SWORD 0x0100
#define IN_HYPER 0x0200
#define IN_OK 0x0400   /* on the menus */
#define IN_BACK 0x0800

#define IN_GUNS (IN_A | IN_B | IN_C)
#define IN_FIRE (IN_GUNS | IN_SWORD | IN_HYPER)

extern uint16_t in_held;
extern uint16_t in_pressed; /* went down this frame */

void input_init(void);
void input_update(void);

#endif
