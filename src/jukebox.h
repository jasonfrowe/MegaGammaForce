#ifndef JUKEBOX_H
#define JUKEBOX_H

#include <stdbool.h>

/* All the music (story/jukebox.txt). The code is an overlay: 'J'. */
void jukebox_start(void);
/* False once it is over. */
bool jukebox_update(void);

#endif
