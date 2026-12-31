#ifndef HISCORE_H
#define HISCORE_H

#include <stdbool.h>
#include <stdint.h>
#include "score.h"

/* The five best of each difficulty, in its order, and of the boss rush. */
#define HS_RUSH 3
#define HS_TABLES 4
#define HS_ENTRIES 5
#define HS_INITIALS 3

typedef struct
{
    uint8_t score[SCORE_DIGITS]; /* most significant first */
    uint8_t name[HS_INITIALS];   /* 0-25, 26 a space */
} hs_entry_t;

extern hs_entry_t hs_table[HS_TABLES][HS_ENTRIES];

/* At the start of the program: an overlay, 'B'. */
void hiscore_load(void);
/* The rest is another: 'H'. */
/* After a game: put its score in table t, if it is worth it, and show it. */
void hiscore_enter(uint8_t t);
/* All the tables, in turn, for the title when nobody is there. */
void hiscore_attract(void);
/* Both screens: false once it is over. */
bool hiscore_update(void);
bool hiscore_worthy(uint8_t t);

#endif
