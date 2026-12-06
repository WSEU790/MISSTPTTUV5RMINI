/* MISST: REPEATER CHECK's listening part and the call sign check. See radio/rptcheck.h. */
#include "radio/rptcheck.h"

void RPT_Listen(RptCheck_t *r)
{
	r->ms = r->last_ms = r->gone_ms = 0;
	r->peak_dbm = -160;
	r->hit = r->opened = r->long_tail = false;
}

bool RPT_Tick(RptCheck_t *r, uint16_t ms, bool carrier, bool open, int dbm)
{
	r->ms = (uint16_t)(r->ms + ms);
	if (r->ms < RPT_SETTLE_MS)
		return false;
	if (!r->hit) {
		if (!carrier)
			return r->ms >= RPT_HIT_MS;  /* nothing came back in time */
		r->hit = true;
	}
	if (carrier) {
		r->last_ms = r->ms;
		r->gone_ms = 0;
		if (dbm > r->peak_dbm)
			r->peak_dbm = (int16_t)dbm;
		r->opened = r->opened || open;
		if (r->ms >= RPT_MAX_MS) {
			r->long_tail = true;
			return true;
		}
		return false;
	}
	r->gone_ms = (uint16_t)(r->gone_ms + ms);
	return r->gone_ms >= RPT_GAP_MS;
}

uint32_t RPT_IdEveryMs(const char *call)
{
	unsigned n = 0;
	bool gmrs = true;

	for (; call[n]; n++)
		if (call[n] == '/' || (n >= 4u && (call[n] < '0' || call[n] > '9')))
			gmrs = false;
	return gmrs && n == 7u ? 900000u : 600000u;
}

bool RPT_CallValid(const char *call)
{
	unsigned n = 0;
	bool letter = false, digit = false;

	for (; call[n]; n++) {
		char c = call[n];
		if (n >= RPT_CALL_MAX)
			return false;
		if (c >= 'A' && c <= 'Z')
			letter = true;
		else if (c >= '0' && c <= '9')
			digit = true;
		else if (c != '/')
			return false;
	}
	return n >= 3u && letter && digit && call[0] != '/' && call[n - 1u] != '/';
}
