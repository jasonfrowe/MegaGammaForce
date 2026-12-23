#ifndef SFX_H
#define SFX_H

#include <stdint.h>
#include "gen/sfx_ids.h"

/* Priorities within a lane, and among the samples: a lower one never cuts
 * off a higher one. */
#define SFX_PRI_FIRE 1
#define SFX_PRI_DESTROY 2
#define SFX_PRI_EVENT 3
#define SFX_PRI_TOP 4

void sfx_init(void);
void sfx_play(uint8_t id, uint8_t priority);
/* Cut off a sample, before something that would starve it. */
void sfx_stop_pcm(void);
void sfx_update(void);

#endif
