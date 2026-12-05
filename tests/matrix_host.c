/* PC test of the Matrix screensaver (src/ui/matrix.c): the screen drawing is recorded here instead. Every cell drawn must
 * be on the screen, every column must keep falling and start again, and a frame must stay small. Writes the last frame
 * as a picture (build/host/matrix.ppm) to look at.
 *
 *     gcc -std=c11 -Wall -Wextra -Werror -Isrc -o build/host/matrix_host tests/matrix_host.c src/ui/matrix.c src/ui/font.c
 *     build/host/matrix_host */
#include <stdio.h>
#include <string.h>
#include "ui/matrix.h"
#include "ui/font.h"
#include "driver/st7735s.h"

static uint16_t px[LCD_HEIGHT][LCD_WIDTH];
static unsigned cells, fails, top_heads;
static int bad_x = -1, bad_y = -1;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

void ST7735S_FillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t color)
{
	if (x + w > LCD_WIDTH || y + h > LCD_HEIGHT) {
		bad_x = x;
		bad_y = y;
		return;
	}
	for (int r = y; r < y + h; r++)
		for (int c = x; c < x + w; c++)
			px[r][c] = color;
}

uint8_t UI_PrintString(const char *s, uint8_t x, uint8_t y, uint16_t fg, uint16_t bg, uint8_t scale)
{
	char ch = *s;

	if (scale != 1 || s[1] || ch < FONT_FIRST || ch > FONT_LAST || x + 6 > LCD_WIDTH || y + 8 > LCD_HEIGHT) {
		bad_x = x;
		bad_y = y;
		return x;
	}
	cells++;
	if (y == 0 && fg == RGB565(200, 255, 210))
		top_heads++;
	for (int r = 0; r < 8; r++)
		for (int c = 0; c < 6; c++)
			px[y + r][x + c] = c < 5 && (gFont5x7[ch - FONT_FIRST][c] >> r & 1) ? fg : bg;
	return (uint8_t)(x + 6);
}

int main(void)
{
	unsigned most = 0, lit = 0;

	memset(px, 0xFF, sizeof px);
	MATRIX_Start(12345u);
	for (int y = 0; y < LCD_HEIGHT; y++)
		for (int x = 0; x < LCD_WIDTH; x++)
			lit += px[y][x] != 0;
	CHECK(lit == 0, "black at the start: %u pixels not", lit);
	lit = 0;
	for (int f = 0; f < 3000; f++) {     /* 4 minutes of rain */
		unsigned before = cells;
		MATRIX_Step();
		if (cells - before > most)
			most = cells - before;
	}
	CHECK(bad_x < 0, "drawn off the screen at (%d, %d)", bad_x, bad_y);
	CHECK(most <= 2u * (LCD_WIDTH / 6) + 2u, "a frame draws %u characters", most);
	CHECK(top_heads >= 100u, "columns start again: %u heads at the top", top_heads);
	for (int y = 0; y < LCD_HEIGHT; y++)
		for (int x = 0; x < LCD_WIDTH; x++)
			lit += px[y][x] != 0;
	CHECK(lit > 300u && lit < LCD_WIDTH * LCD_HEIGHT / 3u, "the screen is rain, not empty or full: %u pixels lit", lit);

	FILE *o = fopen("build/host/matrix.ppm", "wb");
	if (o) {
		fprintf(o, "P6 %d %d 255\n", LCD_WIDTH * 3, LCD_HEIGHT * 3);
		for (int y = 0; y < LCD_HEIGHT * 3; y++)
			for (int x = 0; x < LCD_WIDTH * 3; x++) {
				uint16_t v = px[y / 3][x / 3];
				fputc((v >> 11) << 3, o);
				fputc((v >> 5 & 63) << 2, o);
				fputc((v & 31) << 3, o);
			}
		fclose(o);
	}
	printf("matrix_host: %s (%u characters drawn, at most %u a frame)\n", fails ? "FAILED" : "all passed", cells, most);
	return fails != 0;
}
