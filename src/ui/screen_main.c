/* Open-UV5R-Mini: the main screen (layout in ui/screen_main.h). */
#include "ui/screen_main.h"
#include "driver/st7735s.h"
#include "ui/helper.h"
#include "ui/icons.h"
#include "ui/status.h"
#include "ui/theme.h"

#define BAR_H     11u
#define PANEL_Y0  13u
#define PANEL_H   48u
#define PANEL_GAP 3u
#define BOTTOM_Y  116u

static UiMain_t s_shown;

/* the firmware has no C library: memcpy and memset only (driver/mem.c) */
static int differ(const char *a, const char *b)
{
	while (*a && *a == *b)
		a++, b++;
	return *a != *b;
}

char *UI_FormatFreq(char *b, uint32_t f)
{
	uint32_t mhz = f / 100000u, rest = f % 100000u;
	char *p = b;

	if (mhz >= 1000)                     /* "1296.5000": still 9 characters */
		*p++ = (char)('0' + mhz / 1000);
	*p++ = mhz >= 100 ? (char)('0' + mhz / 100 % 10) : ' ';
	*p++ = (char)('0' + mhz / 10 % 10);
	*p++ = (char)('0' + mhz % 10);
	*p++ = '.';
	for (uint32_t d = 10000u; d > (mhz >= 1000 ? 1u : 0u); d /= 10)
		*p++ = (char)('0' + rest / d % 10);
	*p = 0;
	return b;
}

/* ------------------------------------------------------------------------------------------- status bar */
/* A tag: text in a filled pill, 9 pixels high, the corners rounded off; the value goes inside with its label
 * ("CT 88.5"), so a tag reads as one thing (Sean, 2026-11-24: values outside the bubbles looked odd). Returns the x
 * after it and a 3-pixel gap. */
static uint8_t pill_on(uint8_t x, uint8_t y, const char *text, uint16_t fill, uint16_t around)
{
	uint8_t n = 0, w;

	while (text[n])
		n++;
	w = (uint8_t)(6 * n + 3);
	if (x + w > LCD_WIDTH)
		return x;
	ST7735S_FillRect(x, y, w, 9, fill);
	UI_PrintString(text, (uint8_t)(x + 2), (uint8_t)(y + 1), COLOR_BG, fill, 1);
	ST7735S_FillRect(x, y, 1, 1, around);
	ST7735S_FillRect((uint8_t)(x + w - 1), y, 1, 1, around);
	ST7735S_FillRect(x, (uint8_t)(y + 8), 1, 1, around);
	ST7735S_FillRect((uint8_t)(x + w - 1), (uint8_t)(y + 8), 1, 1, around);
	return (uint8_t)(x + w + 3);
}

static uint8_t pill(uint8_t x, uint8_t y, const char *text, uint16_t fill)
{
	return pill_on(x, y, text, fill, COLOR_BG);
}

static void flag_icon(const Icon_t *icon, uint8_t x, bool on, uint16_t color)
{
	if (on)
		UI_DrawIcon(icon, x, 1, color, COLOR_BAR);
	else
		ST7735S_FillRect(x, 1, icon->w, icon->h, COLOR_BAR);
}

static void draw_battery(const UiMain_t *v)
{
	UiStatus_t s = { .battery = v->battery, .battery_low = v->battery_low, .battery_hide = v->battery_hide,
	                 .timer = v->timer };

	for (unsigned i = 0; i < sizeof s.battery_text; i++)
		s.battery_text[i] = v->battery_text[i];
	UI_DrawBattery(&s);                  /* the same as on every other screen (ui/status.c) */
}

static void draw_status(const UiMain_t *v, bool full)
{
	const UiMain_t *o = &s_shown;
	char b[4];

	if (full) {
		ST7735S_FillRect(0, 0, LCD_WIDTH, BAR_H, COLOR_BAR);
	}
	/* F at the far left, as on every screen (ui/status.h) */
	if (full || v->fkey != o->fkey)
		UI_DrawFKey(v->fkey);
	/* no volume: the radio has a knob. Squelch and dual watch as tags with their value inside, as on the sides */
	if (full || v->squelch != o->squelch) {
		char t[5] = "SQ ";
		t[3] = UI_FormatDec(b, v->squelch, 1)[0];
		t[4] = 0;
		pill_on(12, 1, t, COLOR_DIM, COLOR_BAR);
	}
	if (full || v->dual_watch != o->dual_watch) {
		if (v->dual_watch)
			pill_on(41, 1, "DW", COLOR_INFO, COLOR_BAR);
		else
			ST7735S_FillRect(41, 1, 15, 9, COLOR_BAR);
	}
	/* the icons sit left of x 102 so a battery percentage ("100%", from x 103) has room */
	if (full || v->scan != o->scan || v->scan_hold != o->scan_hold)
		flag_icon(&ICON_STATUS_SCAN, 58, v->scan, v->scan_hold ? COLOR_RX : COLOR_WARN);
	if (full || v->lamp != o->lamp || v->strobe != o->strobe)
		flag_icon(&ICON_STATUS_LAMP, 69, v->lamp, v->strobe ? COLOR_TX : COLOR_WARN);
	if (full || v->warning != o->warning)
		flag_icon(&ICON_STATUS_WARNING, 80, v->warning, COLOR_TX);
	if (full || v->locked != o->locked)
		flag_icon(&ICON_STATUS_LOCK, 92, v->locked, COLOR_WARN);
	if (full || v->battery != o->battery || v->battery_low != o->battery_low || v->battery_hide != o->battery_hide
	    || v->timer != o->timer || differ(v->battery_text, o->battery_text))
		draw_battery(v);
}

/* ------------------------------------------------------------------------------------------- side panels */
static uint8_t panel_y(uint8_t side) { return (uint8_t)(PANEL_Y0 + side * (PANEL_H + PANEL_GAP)); }

static void draw_meter(uint8_t y, int8_t lit, uint8_t state)
{
	if (lit < 0) {
		ST7735S_FillRect(104, y, 22, 9, COLOR_BG);
		return;
	}
	for (int i = 0; i < UI_METER_BARS; i++) {
		uint8_t h = (uint8_t)(3 + i), x = (uint8_t)(105 + 3 * i);
		uint16_t c = i < lit ? (state == UI_STATE_TX ? COLOR_TX : COLOR_RX) : COLOR_FAINT;
		if (h < 9)
			ST7735S_FillRect(x, y, 2, (uint8_t)(9 - h), COLOR_BG);
		ST7735S_FillRect(x, (uint8_t)(y + 9 - h), 2, h, c);
	}
}



/* the time since the last reception goes where the icon and the meter are, while there is nothing to show there */
static bool ago(const UiSide_t *s) { return s->since[0] && s->state == UI_STATE_IDLE && s->meter <= 0; }

static void draw_ago(const UiSide_t *s, uint8_t y)
{
	char b[7] = "      ";
	unsigned n = 0;

	while (s->since[n])
		n++;
	for (unsigned i = 0; i < n; i++)
		b[6u - n + i] = s->since[i];
	UI_PrintString(b, 91, y, s->since_new ? COLOR_RX : COLOR_DIM, COLOR_BG, 1);
}

static uint16_t freq_color(const UiSide_t *s, bool active)
{
	if (s->state == UI_STATE_TX)
		return COLOR_TX;
	if (s->state == UI_STATE_RX)
		return COLOR_RX;
	return active ? COLOR_TEXT : COLOR_DIM;
}

static void draw_tags(const UiSide_t *s, uint8_t y, bool active)
{
	uint16_t c = active ? COLOR_INFO : COLOR_DIM;
	uint8_t x = 2;

	ST7735S_FillRect(0, y, LCD_WIDTH, 9, COLOR_BG);
	if (s->wfm)                          /* receive only: no power letter */
		x = pill(x, y, "WFM", c);
	else {
		x = pill(x, y, s->am > 1 ? "USB" : s->am ? "AM" : "FM", c);
		x = pill(x, y, s->narrow ? "N" : "W", c);
		x = pill(x, y, s->high_power ? "H" : "L", active && s->high_power ? COLOR_WARN : c);   /* power as a letter */
	}
	if (s->shift)
		x = pill(x, y, s->shift > 0 ? "+" : "-", c);
	if (s->tone_kind != UI_TONE_NONE) {
		/* "CT 88.5"; a DCS code already says what it is ("D023N"), and so does a split "88.5/D023N" */
		char t[18], *p = t;
		const char *q = s->tone;
		bool split = false;
		for (const char *r = q; *r; r++)
			split |= *r == '/';
		if (s->tone_kind == UI_TONE_CTCSS && !split) {
			*p++ = 'C'; *p++ = 'T'; *p++ = ' ';
		}
		while (*q && p < t + sizeof t - 1)
			*p++ = *q++;
		*p = 0;
		pill(x, y, t, c);
	}
}

static void draw_side(const UiMain_t *v, uint8_t n, bool full)
{
	const UiSide_t *s = &v->side[n], *o = &s_shown.side[n];
	bool active = v->active == n, was = s_shown.active == n;
	bool typing = active && v->entry[0], typed = was && s_shown.entry[0];
	uint8_t y = panel_y(n);
	char b[12];

	if (full || active != was) {
		UI_DrawIcon(n ? &ICON_SIDE_B : &ICON_SIDE_A, 2, (uint8_t)(y + 1), active ? COLOR_ACCENT : COLOR_DIM, COLOR_BG);
		ST7735S_FillRect(0, (uint8_t)(y + PANEL_H - 1), LCD_WIDTH, 1, active ? COLOR_ACCENT : COLOR_BAR);
	}
	if (full || active != was || differ(s->label, o->label))
		UI_PrintPadded(s->label[0] ? s->label : "VFO", 14, (uint8_t)(y + 2), active ? COLOR_TEXT : COLOR_DIM, COLOR_BG, 12);
	bool a = ago(s), changed = full || a != ago(o);
	if (changed)
		ST7735S_FillRect(91, (uint8_t)(y + 1), 37, 9, COLOR_BG);
	if (a && (changed || differ(s->since, o->since) || s->since_new != o->since_new))
		draw_ago(s, (uint8_t)(y + 2));
	if (!a && (changed || s->state != o->state)) {
		if (s->state == UI_STATE_IDLE)
			ST7735S_FillRect(92, (uint8_t)(y + 1), 9, 9, COLOR_BG);
		else
			UI_DrawIcon(s->state == UI_STATE_TX ? &ICON_STATE_TX : &ICON_STATE_RX, 92, (uint8_t)(y + 1),
			            s->state == UI_STATE_TX ? COLOR_TX : COLOR_RX, COLOR_BG);
	}
	if (!a && (changed || s->meter != o->meter || s->state != o->state))
		draw_meter((uint8_t)(y + 1), s->meter, s->state);
	if (typing) {
		if (full || !typed || differ(v->entry, s_shown.entry))
			UI_PrintString(v->entry, 10, (uint8_t)(y + 14), COLOR_WARN, COLOR_BG, 2);
	} else if (full || typed || active != was || s->freq != o->freq || differ(s->big, o->big) || s->state != o->state) {
		const char *t = s->big[0] ? s->big : UI_FormatFreq(b, s->freq);
		unsigned len = 0;
		while (t[len])
			len++;
		if (len <= 9) {                         /* large, 9 characters */
			char p[10];
			unsigned i = 0;
			for (; i < 9 && t[i]; i++)
				p[i] = t[i];
			for (; i < 9; i++)
				p[i] = ' ';
			p[9] = 0;
			UI_PrintString(p, 10, (uint8_t)(y + 14), freq_color(s, active), COLOR_BG, 2);
		} else {
			/* too long for large: two lines of small text, split at the space nearest the middle (dropped), or
			 * half way through a name with no space */
			char l1[13], l2[13];
			unsigned cut = (len + 1) / 2, skip = 0, i;
			for (unsigned d = 0; d <= len / 2; d++) {
				if (cut >= d && cut - d > 0 && t[cut - d] == ' ') { cut -= d; skip = 1; break; }
				if (cut + d < len && t[cut + d] == ' ') { cut += d; skip = 1; break; }
			}
			for (i = 0; i < cut && i < 12; i++)
				l1[i] = t[i];
			l1[i] = 0;
			for (i = 0; cut + skip + i < len && i < 12; i++)
				l2[i] = t[cut + skip + i];
			l2[i] = 0;
			ST7735S_FillRect(10, (uint8_t)(y + 14), 108, 14, COLOR_BG);
			UI_PrintString(l1, 10, (uint8_t)(y + 14), freq_color(s, active), COLOR_BG, 1);
			UI_PrintString(l2, 10, (uint8_t)(y + 22), freq_color(s, active), COLOR_BG, 1);
		}
	}
	if (full || active != was || s->am != o->am || s->narrow != o->narrow || s->wfm != o->wfm || s->high_power != o->high_power
	    || s->shift != o->shift || s->tone_kind != o->tone_kind || differ(s->tone, o->tone))
		draw_tags(s, (uint8_t)(y + 35), active);
}

/* ------------------------------------------------------------------------------------------- MISST: cards style
 * MAIN STYLE CARDS (UI_MainSetStyle): the side keys act on in a large outlined card, its outline blue, green while
 * receiving and red while transmitting; the frequency large with its last two digits small, outlined tags with the
 * power at the right, a dotted meter. The other side in a compact card under it. The cards swap when A/B changes
 * the side. The layout idea is Ferrite's (FerriteFW, for the Radtel RT-950 Pro); this code is our own.
 *
 *   y 0-10    status bar, as in the classic style
 *   y 12-68   the active side's card
 *   y 72-109  the other side's card
 *   y 116-127 notifications as in the classic style; key hints when there are none */
#define C_PANEL  RGB565(20, 27, 36)      /* inside a card */
#define C_EDGE   RGB565(48, 60, 74)      /* a quiet card's outline, a tag's outline, unlit meter dots */
#define CA_Y     12u
#define CA_H     57u
#define CB_Y     72u
#define CB_H     38u
#define DOTS     UI_DOTS

static uint8_t s_style, s_style_shown = 0xFF;

void UI_MainSetStyle(uint8_t style) { s_style = style; }

static uint16_t state_color(const UiSide_t *s, uint16_t idle)
{
	return s->state == UI_STATE_TX ? COLOR_TX : s->state == UI_STATE_RX ? COLOR_RX : idle;
}

static void outline(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t c)
{
	ST7735S_FillRect(x, y, w, 1, c);
	ST7735S_FillRect(x, (uint8_t)(y + h - 1), w, 1, c);
	ST7735S_FillRect(x, y, 1, h, c);
	ST7735S_FillRect((uint8_t)(x + w - 1), y, 1, h, c);
}

static unsigned slen(const char *t)
{
	unsigned n = 0;
	while (t[n])
		n++;
	return n;
}

/* the badge, the label and the state at the right of a card's first line */
static void card_head(const UiSide_t *s, uint8_t n, uint8_t y, bool big)
{
	char b[2] = { n ? 'B' : 'A', 0 }, r[6] = "";
	uint16_t bc = big ? state_color(s, COLOR_ACCENT) : state_color(s, COLOR_DIM), rc = COLOR_DIM;

	ST7735S_FillRect(4, (uint8_t)(y + 3), 9, 9, bc);
	UI_PrintString(b, 6, (uint8_t)(y + 4), C_PANEL, bc, 1);
	UI_PrintPadded(s->label[0] ? s->label : "VFO", 16, (uint8_t)(y + 4), big ? COLOR_DIM : COLOR_DIM, C_PANEL, 12);
	if (s->state == UI_STATE_RX && s->smeter[0]) {   /* the S-meter reading in place of RX */
		for (unsigned i = 0; i < 5 && s->smeter[i]; i++)
			r[i] = s->smeter[i], r[i + 1] = 0;
		rc = COLOR_RX;
	} else if (s->state != UI_STATE_IDLE) {
		r[0] = s->state == UI_STATE_TX ? 'T' : 'R';
		r[1] = 'X';
		r[2] = 0;
		rc = state_color(s, COLOR_DIM);
	} else if (ago(s)) {
		for (unsigned i = 0; i < 5 && s->since[i]; i++)
			r[i] = s->since[i], r[i + 1] = 0;
		rc = s->since_new ? COLOR_RX : COLOR_DIM;
	} else if (!big) {
		r[0] = 'I'; r[1] = 'D'; r[2] = 'L'; r[3] = 'E'; r[4] = 0;
	}
	ST7735S_FillRect(94, (uint8_t)(y + 4), 30, 8, C_PANEL);
	UI_PrintString(r, (uint8_t)(124 - 6 * slen(r) + 1), (uint8_t)(y + 4), rc, C_PANEL, 1);
}

/* the large frequency (last two digits small), a channel name, or the digits being typed */
static void card_freq(const UiMain_t *v, const UiSide_t *s, uint8_t y)
{
	char b[12];
	uint16_t c = state_color(s, COLOR_TEXT);

	ST7735S_FillRect(3, (uint8_t)(y + 14), 122, 16, C_PANEL);
	if (v->entry[0]) {
		UI_PrintString(v->entry, 4, (uint8_t)(y + 15), COLOR_WARN, C_PANEL, 2);
		return;
	}
	if (s->big[0]) {
		unsigned len = slen(s->big);
		if (len <= 9) {
			UI_PrintString(s->big, 4, (uint8_t)(y + 15), c, C_PANEL, 2);
		} else {                         /* two small lines, cut at the middle */
			char l1[13], l2[13];
			unsigned cut = (len + 1) / 2, i;
			for (i = 0; i < cut; i++)
				l1[i] = s->big[i];
			l1[i] = 0;
			for (i = 0; cut + i < len && i < 12; i++)
				l2[i] = s->big[cut + i];
			l2[i] = 0;
			UI_PrintString(l1, 4, (uint8_t)(y + 15), c, C_PANEL, 1);
			UI_PrintString(l2, 4, (uint8_t)(y + 23), c, C_PANEL, 1);
		}
		return;
	}
	UI_FormatFreq(b, s->freq);
	unsigned len = slen(b);
	char tail[3] = { b[len - 2], b[len - 1], 0 };
	b[len - 2] = 0;
	uint8_t x = UI_PrintString(b, 4, (uint8_t)(y + 15), c, C_PANEL, 2);
	UI_PrintString(tail, (uint8_t)(x + 1), (uint8_t)(y + 22), s->state == UI_STATE_IDLE ? COLOR_DIM : c, C_PANEL, 1);
}

static uint8_t tag(uint8_t x, uint8_t y, const char *t, uint16_t c)
{
	uint8_t w = (uint8_t)(6 * slen(t) + 5);

	outline(x, y, w, 11, C_EDGE);
	UI_PrintString(t, (uint8_t)(x + 3), (uint8_t)(y + 2), c, C_PANEL, 1);
	return (uint8_t)(x + w + 2);
}

/* the tone as a tag says it: "T88.5", "D023N", "88.5/D023N" */
static void tone_text(const UiSide_t *s, char *t)
{
	const char *q = s->tone;
	bool split = false;

	for (const char *r = q; *r; r++)
		split |= *r == '/';
	if (s->tone_kind == UI_TONE_CTCSS && !split)
		*t++ = 'T';
	while (*q)
		*t++ = *q++;
	*t = 0;
}

static void card_tags(const UiSide_t *s, uint8_t y)
{
	uint8_t x = 4, end = 125;
	char t[16];

	ST7735S_FillRect(3, y, 122, 11, C_PANEL);
	if (!s->wfm) {                       /* the power at the right */
		const char *p = s->high_power ? "HIGH" : "LOW";
		end = (uint8_t)(124 - (6 * slen(p) + 5));
		tag(end, y, p, s->high_power ? COLOR_WARN : COLOR_INFO);
	}
	const char *mode = s->wfm ? "WFM" : s->am > 1 ? "USB" : s->am ? "AM" : "FM";
	x = tag(x, y, mode, COLOR_INFO);
	if (!s->wfm)
		x = tag(x, y, s->narrow ? "N" : "W", COLOR_INFO);
	if (s->tone_kind != UI_TONE_NONE) {
		tone_text(s, t);
		if (x + 6 * slen(t) + 5 < end)
			x = tag(x, y, t, COLOR_INFO);
	}
	if (s->shift && x + 11 < end)
		tag(x, y, s->shift > 0 ? "+" : "-", COLOR_INFO);
}

static void card_meter(const UiSide_t *s, uint8_t y)
{
	int lit = s->dots >= 0 ? (s->dots > DOTS ? DOTS : s->dots)
	          : s->meter > 0 ? (s->meter * DOTS + UI_METER_BARS / 2) / UI_METER_BARS : 0;
	uint16_t c = s->state == UI_STATE_TX ? COLOR_TX : COLOR_RX;

	for (int i = 0; i < DOTS; i++)
		ST7735S_FillRect((uint8_t)(4 + 6 * i), y, 4, 4, i < lit ? c : C_EDGE);
}

/* the other side: its name or frequency, and what it is set to in one line */
static void card_small(const UiSide_t *s, uint8_t y)
{
	char b[12], t[32], *p = t;          /* mode, tone (13), shift, power: under 32 */

	ST7735S_FillRect(3, (uint8_t)(y + 14), 122, 20, C_PANEL);
	UI_FormatFreq(b, s->freq);
	if (s->big[0]) {
		char nm[13];
		unsigned i;
		for (i = 0; i < 12 && s->big[i]; i++)
			nm[i] = s->big[i];
		nm[i] = 0;
		UI_PrintString(nm, 4, (uint8_t)(y + 15), COLOR_TEXT, C_PANEL, 1);
		b[slen(b) - 2] = 0;              /* "462.625" at the right */
		const char *f = b[0] == ' ' ? b + 1 : b;
		UI_PrintString(f, (uint8_t)(124 - 6 * slen(f) + 1), (uint8_t)(y + 15), COLOR_DIM, C_PANEL, 1);
	} else
		UI_PrintString(b[0] == ' ' ? b + 1 : b, 4, (uint8_t)(y + 15), COLOR_TEXT, C_PANEL, 1);
	const char *m = s->wfm ? "WFM" : s->am > 1 ? "USB" : s->am ? "AM" : "FM";
	while (*m)
		*p++ = *m++;
	if (!s->wfm) {
		*p++ = '-';
		*p++ = s->narrow ? 'N' : 'W';
	}
	if (s->tone_kind != UI_TONE_NONE) {
		*p++ = ' ';
		tone_text(s, p);
		while (*p)
			p++;
	}
	if (s->shift) {
		*p++ = ' ';
		*p++ = s->shift > 0 ? '+' : '-';
	}
	if (!s->wfm) {
		*p++ = ' ';
		*p++ = s->high_power ? 'H' : 'L';
	}
	*p = 0;
	t[20] = 0;
	UI_PrintString(t, 4, (uint8_t)(y + 25), COLOR_DIM, C_PANEL, 1);
}

static bool tags_differ(const UiSide_t *s, const UiSide_t *o)
{
	return s->am != o->am || s->narrow != o->narrow || s->wfm != o->wfm || s->high_power != o->high_power
	       || s->shift != o->shift || s->tone_kind != o->tone_kind || differ(s->tone, o->tone);
}

static bool head_differs(const UiSide_t *s, const UiSide_t *o)
{
	return s->state != o->state || differ(s->label, o->label) || ago(s) != ago(o) || differ(s->since, o->since)
	       || s->since_new != o->since_new || differ(s->smeter, o->smeter);
}

static void draw_cards(const UiMain_t *v, bool full)
{
	const UiMain_t *o = &s_shown;
	uint8_t a = v->active ? 1 : 0, b = (uint8_t)(1 - a);
	const UiSide_t *s = &v->side[a], *os = &o->side[a], *t = &v->side[b], *ot = &o->side[b];

	if (v->active != o->active)
		full = true;                     /* the cards swap */
	if (full) {
		ST7735S_FillRect(2, CA_Y + 1, 124, CA_H - 2, C_PANEL);
		ST7735S_FillRect(2, CB_Y + 1, 124, CB_H - 2, C_PANEL);
		outline(1, CB_Y, 126, CB_H, C_EDGE);
	}
	/* the active side */
	if (full || s->state != os->state)
		outline(1, CA_Y, 126, CA_H, state_color(s, COLOR_ACCENT));
	if (full || head_differs(s, os))
		card_head(s, a, CA_Y, true);
	if (full || s->freq != os->freq || differ(s->big, os->big) || s->state != os->state || differ(v->entry, o->entry))
		card_freq(v, s, CA_Y);
	if (full || tags_differ(s, os))
		card_tags(s, CA_Y + 33u);
	if (full || s->meter != os->meter || s->dots != os->dots || s->state != os->state)
		card_meter(s, CA_Y + 48u);
	/* the other side */
	if (full || head_differs(t, ot))
		card_head(t, b, CB_Y, false);
	if (full || t->freq != ot->freq || differ(t->big, ot->big) || tags_differ(t, ot))
		card_small(t, CB_Y);
	/* notifications, or the keys */
	if (full || differ(v->bottom, o->bottom) || v->bottom_color != o->bottom_color || differ(v->clock, o->clock)) {
		if (v->bottom[0])
			UI_PrintPadded(v->bottom, 0, BOTTOM_Y + 2, v->bottom_color, COLOR_BG, 21);
		else {
			ST7735S_FillRect(0, BOTTOM_Y, LCD_WIDTH, LCD_HEIGHT - BOTTOM_Y, COLOR_BG);
			uint8_t x = UI_PrintString("A/B", 2, BOTTOM_Y + 2, COLOR_TEXT, COLOR_BG, 1);
			UI_PrintString(" SIDE", x, BOTTOM_Y + 2, COLOR_DIM, COLOR_BG, 1);
			if (v->clock[0])             /* the clock in place of the MENU hint */
				UI_PrintString(v->clock, (uint8_t)(126 - 6 * slen(v->clock) + 1), BOTTOM_Y + 2, COLOR_TEXT, COLOR_BG, 1);
			else {
				x = UI_PrintString("MENU", 70, BOTTOM_Y + 2, COLOR_TEXT, COLOR_BG, 1);
				UI_PrintString(" SET", x, BOTTOM_Y + 2, COLOR_DIM, COLOR_BG, 1);
			}
		}
	}
}

/* ------------------------------------------------------------------------------------------- whole screen */
void UI_MainDraw(const UiMain_t *v, bool full)
{
	if (s_style != s_style_shown)
		full = true;
	s_style_shown = s_style;
	if (full)
		ST7735S_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BG);
	draw_status(v, full);
	if (s_style == UI_STYLE_CARDS) {
		draw_cards(v, full);
		s_shown = *v;
		return;
	}
	draw_side(v, 0, full);
	draw_side(v, 1, full);
	if (full || differ(v->bottom, s_shown.bottom) || v->bottom_color != s_shown.bottom_color)
		UI_PrintPadded(v->bottom, 0, BOTTOM_Y + 2, v->bottom_color, COLOR_BG, 21);
	s_shown = *v;
}
