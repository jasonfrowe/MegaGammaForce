#ifndef ROCKETS_H
#define ROCKETS_H

/*
 * Stage 7's rockets. The rail bases fire them up the screen from behind: one
 * shows its nose under the ship, blinking red and yellow and hissing, then
 * shoots up. Touching it is death, and shots stop on it.
 */
/* Only on a stage with rockets: they are in its overlay. */
__attribute__((noinline)) void rockets_reset(void);
/* After tgt_clear() and before player_update(). */
__attribute__((noinline)) void rockets_update(void);

#endif
