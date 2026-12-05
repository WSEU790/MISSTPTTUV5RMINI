/* MISST: the Matrix rain screensaver. See ui/matrix.h.
 *
 * The screen is 21 columns of 6 x 8 pixel characters, 16 rows. Each column has a falling trail: a bright head, a green
 * body that now and then changes a character, and its end wiped back to black. A column falls 1 row every 1-3 frames
 * and starts again above the top, with another length and speed, once its trail has left the screen. Each step draws
 * only the few cells that change, so it is light on the radio. */
#include "ui/matrix.h"
#include "ui/helper.h"
#include "driver/st7735s.h"

#define COLS     (LCD_WIDTH / 6)
#define ROWS     (LCD_HEIGHT / 8)
#define X0       ((LCD_WIDTH - COLS * 6) / 2)
#define C_BLACK  RGB565(0, 0, 0)
#define C_HEAD   RGB565(200, 255, 210)   /* the falling head: nearly white */
#define C_BODY   RGB565(0, 230, 65)      /* the trail */
#define C_DIM    RGB565(0, 110, 30)      /* a character changing in the trail */

static struct {
	int16_t head;                        /* the head's row; above the screen while < 0 */
	uint8_t len, speed, wait;
} s_col[COLS];
static uint32_t s_rand;

/* the font's characters (ui/font.h has 0x20-0x5F) */
static const char CHARS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ$%&*+<=>?@#[]^MISST";

static uint32_t rnd(void)
{
	s_rand = s_rand * 1103515245u + 12345u;
	return s_rand >> 16;
}

static void cell(int c, int r, uint16_t fg)
{
	char t[2] = { CHARS[rnd() % (sizeof CHARS - 1u)], 0 };

	if (r >= 0 && r < ROWS)
		UI_PrintString(t, (uint8_t)(X0 + c * 6), (uint8_t)(r * 8), fg, C_BLACK, 1);
}

static void restart(int c)
{
	s_col[c].head = (int16_t)(-1 - (int)(rnd() % ROWS));   /* a while above the top, so the columns don't fall together */
	s_col[c].len = (uint8_t)(4u + rnd() % 10u);
	s_col[c].speed = (uint8_t)(1u + rnd() % 3u);
	s_col[c].wait = 0;
}

void MATRIX_Start(uint32_t seed)
{
	s_rand = seed | 1u;
	ST7735S_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, C_BLACK);
	for (int c = 0; c < COLS; c++)
		restart(c);
}

void MATRIX_Step(void)
{
	for (int c = 0; c < COLS; c++) {
		int h, end;

		if (++s_col[c].wait < s_col[c].speed)
			continue;
		s_col[c].wait = 0;
		h = s_col[c].head;
		end = h - s_col[c].len;
		cell(c, h - 1, C_BODY);          /* the old head joins the trail */
		if (s_col[c].len > 5 && rnd() % 4u == 0)
			cell(c, h - 2 - (int)(rnd() % (s_col[c].len - 3u)), C_DIM);   /* a character in the trail changes */
		if (end >= 0 && end < ROWS)
			ST7735S_FillRect((uint8_t)(X0 + c * 6), (uint8_t)(end * 8), 6, 8, C_BLACK);
		cell(c, h, C_HEAD);
		if (++s_col[c].head - s_col[c].len > ROWS)
			restart(c);
	}
}
