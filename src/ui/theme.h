/* MISST (Open-UV5R-Mini): the screen's colours, in one place so every screen looks the same (RGB565).
 * The MISST theme, after misstptt.com: a deep navy background, slate panels and text, sky-blue selections, the
 * brand's violet for the name and amber for warnings. */
#ifndef UI_THEME_H
#define UI_THEME_H

#include "driver/st7735s.h"

#define COLOR_BG       RGB565(14, 20, 27)       /* screen background: MISST navy */
#define COLOR_BAR      RGB565(37, 46, 55)       /* status bar and panel rules: MISST card slate */
#define COLOR_TEXT     RGB565(240, 243, 245)    /* main text: the active side's frequency */
#define COLOR_DIM      RGB565(100, 116, 139)    /* secondary text, the side not in use, unlit icons */
#define COLOR_FAINT    RGB565(37, 46, 55)       /* unlit meter bars */
#define COLOR_ACCENT   RGB565(14, 165, 233)     /* the active side's badge, selections: MISST sky */
#define COLOR_INFO     RGB565(125, 211, 252)    /* tags: modulation, bandwidth, tones: light sky */
#define COLOR_BRAND    RGB565(140, 64, 217)     /* the MISST name and mark: violet */
#define COLOR_RX       RGB565(34, 197, 94)      /* receiving */
#define COLOR_TX       RGB565(239, 68, 68)      /* transmitting, errors */
#define COLOR_WARN     RGB565(251, 191, 36)     /* typing, lamp, warnings: MISST amber */

#endif
