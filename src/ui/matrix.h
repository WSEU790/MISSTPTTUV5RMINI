/* MISST: the screensaver, green characters falling down the screen as in the film The Matrix (MENU -> SYSTEM ->
 * SCREENSAVER, app.c). MATRIX_Start clears the screen; each MATRIX_Step moves the rain on by one frame. */
#ifndef UI_MATRIX_H
#define UI_MATRIX_H

#include <stdint.h>

#define MATRIX_FRAME_MS 80u              /* the time between two steps */

void MATRIX_Start(uint32_t seed);
void MATRIX_Step(void);

#endif
