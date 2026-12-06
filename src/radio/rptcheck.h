/* MISST: REPEATER CHECK. One press: the radio transmits on the selected side, with its tone, sends the user's call
 * sign in Morse (the identification a licence asks for, so the check is not an unidentified key-up), lets go, and
 * listens for the repeater's tail: the repeater keeps transmitting for a moment after its input goes quiet. The report
 * says whether it came back, how strong (the S-meter), how long the tail lasted, and whether the receive tone opened
 * the squelch (a carrier that never opens it: the wrong tone set on receive).
 *
 * Pure logic, no hardware: app/app.c keys the radio and feeds the listening part each tick (tests/radio_host.c). */
#ifndef RADIO_RPTCHECK_H
#define RADIO_RPTCHECK_H

#include <stdbool.h>
#include <stdint.h>

#define RPT_WPM       20u                 /* the call sign's Morse speed */
#define RPT_SETTLE_MS 80u                 /* after letting go: the receiver is not back yet */
#define RPT_HIT_MS    1000u               /* the repeater's carrier is there within this, or it did not answer */
#define RPT_GAP_MS    250u                /* the tail is over once the carrier has been gone this long */
#define RPT_MAX_MS    6000u               /* a carrier longer than this: still on (someone else, or a long hang time) */
#define RPT_CALL_MAX  10u

typedef struct {
	uint16_t ms;                          /* since letting go */
	uint16_t last_ms;                     /* when the carrier was last there: the tail's length */
	uint16_t gone_ms;                     /* how long it has been gone */
	int16_t  peak_dbm;                    /* the strongest reading in the tail */
	bool     hit;                         /* the repeater came back */
	bool     opened;                      /* the squelch opened on it (the receive tone matched) */
	bool     long_tail;                   /* still there at RPT_MAX_MS */
} RptCheck_t;

void RPT_Listen(RptCheck_t *r);           /* transmit has just ended */
/* Every tick: ms since the last call; carrier: a signal is there (RADIO_Carrier); open: the squelch is open (the tone
 * matched); dbm: the signal strength. true once the check is over: then read r. */
bool RPT_Tick(RptCheck_t *r, uint16_t ms, bool carrier, bool open, int dbm);

/* A call sign as a licence gives it: 3 to 10 of A-Z, 0-9 and '/', at least one letter and one digit, not starting or
 * ending with '/'. Amateur (W1AW, KD2ABC, VE3/W1AW) and GMRS (WRAB123, KAE1234) both pass. Lower case is not. */
bool RPT_CallValid(const char *call);

/* AUTO ID: how often the call sign is due. A GMRS call (7 characters, the last 3 digits, no '/': WRAB123, KAE1234):
 * 15 minutes (47 CFR 95.1751); anything else is taken as amateur: 10 minutes (47 CFR 97.119). */
uint32_t RPT_IdEveryMs(const char *call);

#endif
