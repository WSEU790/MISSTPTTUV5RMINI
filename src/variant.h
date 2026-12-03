/* Open-UV5R-Mini: which kind of UV-5R Mini an image is for (AGENTS.md rule 4: never cross them).
 *
 * All the code is the same and compiled once. Each kind is one small file of values, and the linker puts exactly one
 * of them in an image (Makefile):
 *   src/variant/nrf.c    NRF  (stock V0.27): `make`, the only kind tried on a radio
 *   src/variant/nrfb.c   NRFB (stock V0.04): `make nrfb`, `make ufw-nrfb`
 *
 * The board is the same (docs/RE-NOTES.md, "NRF (V0.27) and NRFB (V0.04)"); calibration, channels and settings sit
 * at the same external-flash addresses (Codeplug Studio traced them on V0.04). What differs:
 *   - the internal flash's VM area (settings store; the update loader is parked at its top, update/update.h);
 *   - BK4819 REG_37 (the TX/RX switch and init): all three stock writes;
 *   - the RF chip's set-up, when the chip says it is a BK4829 (driver/bk4819.c);
 *   - PB9: on NRFB there is no sound from the speaker without it;
 *   - the mic sensitivity calibration byte (external 0xF210): 5 bits on V0.27, 6 on V0.04. */
#ifndef VARIANT_H
#define VARIANT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	const char *target;     /* shown in MENU -> ABOUT */
	uint32_t    vm_addr;    /* internal flash: the VM area (the app-area directory of the stock file) */
	uint32_t    vm_end;
	uint16_t    reg37;      /* BK4819 REG_37 */
	uint8_t     mic_mask;   /* of the calibration byte at external flash 0xF210 */
	bool        pb9_speaker; /* PB9 switches the speaker too, not only the RX LED (driver/io.c) */
	uint8_t     amp_ms;     /* from the speaker's switches on until it can be heard */
	bool        bk4829;     /* the RF chip may be a BK4829: BK4819_Init asks it (REG_00) */
} Variant_t;

extern const Variant_t gVariant;
extern const uint32_t  gVariantKind;     /* SYS_KIND_* (module/map.h), also in the system header: the core compares them */

/* Read by tools/uv5r_flasher.py before it sends an image (roadmap 1.9): this app has our update mode, and these are
 * the only flash windows its code can erase or program. Must match WRITABLE in driver/flash.c (the core's):
 * the app slot above the core, and the last 16 KB of this kind's VM area (tests/flasher_guard.py). */
extern const char UPDATE_Marker[];

#endif
