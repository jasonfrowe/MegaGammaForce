#ifndef CUTSCENE_H
#define CUTSCENE_H

#include <stdbool.h>
#include <stdint.h>

/* The story (story/script.txt): scene n comes before stage n, from 0, and
 * the epilogue after the last. The code is an overlay: 'S'. */
#define SCENE_EPILOGUE 9

extern volatile uint8_t no_cutscenes; /* poked by test scripts */

void cutscene_start(uint8_t n);
/* False once it is over. */
bool cutscene_update(void);

#endif
