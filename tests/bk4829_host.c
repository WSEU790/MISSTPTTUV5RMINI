/* PC test of the RF chip's driver with the radio core on top (tests/bk4829_host.py): driver/bk4819.c and radio/radio.c
 * as they are, the three-wire bus decoded here into register writes. A chip that says 0x4829 on an NRFB radio must get
 * the BK4829's set-up, receive and transmit order; every other one exactly the BK4819's. That the values are right for
 * a radio is not something this can show. */
#include <stdio.h>
#include <string.h>
#include "radio/radio.h"
#include "radio/txlock.h"
#include "radio/tones.h"
#include "store/calib.h"
#include "board.h"
#include "driver/bk4819.h"
#include "driver/io.h"
#include "variant.h"

/* ---- the chip at the end of the bus */
static uint16_t regs[128], chip_id;
static bool amp, led_rx;
static struct { uint8_t r; uint16_t v; } log_[512];
static unsigned n_log;
static bool scn = true, sck, sda, out_bit;
static unsigned bits;
static uint32_t sh;

static void chip_write(uint8_t r, uint16_t v)
{
	if (n_log < 512) { log_[n_log].r = r; log_[n_log].v = v; n_log++; }
	regs[r] = v;
	if (r == 0x00)
		regs[0] = chip_id;
}
void GPIO_Write(uint8_t pin, bool on)
{
	static uint16_t rd;
	if (pin == PIN_BK4819_SCN) {
		if (on && !scn && bits == 24 && !(sh >> 16 & 0x80))
			chip_write((uint8_t)(sh >> 16 & 0x7F), (uint16_t)sh);
		if (!on) { bits = 0; sh = 0; }
		scn = on;
	} else if (pin == PIN_SPEAKER_AMP)
		amp = on;
	else if (pin == PIN_LED_RX)
		led_rx = on;
	else if (pin == PIN_BK4819_SDATA)
		sda = on;
	else if (pin == PIN_BK4819_SCK) {
		if (on && !sck && !scn) {
			if (bits >= 8 && (sh >> (bits - 8) & 0x80)) {      /* a read: the answer, top bit first */
				if (bits == 8)
					rd = regs[sh & 0x7F];
				out_bit = rd >> (23 - bits) & 1;
				sh <<= 1;
				bits++;
			} else {
				sh = sh << 1 | sda;
				bits++;
			}
		}
		sck = on;
	}
}
void GPIO_SetBit(uint8_t pin) { GPIO_Write(pin, true); }
void GPIO_ClearBit(uint8_t pin) { GPIO_Write(pin, false); }
bool GPIO_CheckBit(uint8_t pin) { return pin == PIN_BK4819_SDATA ? out_bit : false; }
void GPIO_ConfigOutput(uint8_t pin, bool v) { GPIO_Write(pin, v); }
void GPIO_ConfigInput(uint8_t pin, bool u) { (void)pin; (void)u; }
void GPIO_SetPullUp(uint8_t pin, bool on) { (void)pin; (void)on; }
void GPIO_SetInput(uint8_t pin) { (void)pin; }
void GPIO_SetOutput(uint8_t pin) { (void)pin; }

/* driver/io.c is the real one: the speaker pins, and the TX LED in the power domain's registers */
/* driver/io.c is the real one; the TX LED is in the power domain's registers (tests/bk4829_host.py) */
static uint8_t p33[256];
#define led_tx ((p33[P33_PR_OUT & 255] >> LED_TX_PR_BIT & 1) != 0)
uint8_t P33_Read(uint16_t a) { return p33[a & 255]; }
void P33_Write(uint16_t a, uint8_t v) { p33[a & 255] = v; }
void SYSTEM_DelayUs(uint32_t us) { (void)us; }
void SYSTEM_DelayMs(uint32_t ms) { if (n_log < 512) { log_[n_log].r = 0xFF; log_[n_log].v = (uint16_t)ms; n_log++; } }
static uint32_t clk;
uint32_t SYSTEM_Raw(void) { return clk += 50u; }
uint32_t SYSTEM_TicksPerSec(void) { return 375000u; }
void SYSTEM_WatchdogClear(void) {}
void EXTFLASH_Read(uint32_t a, uint8_t *b, uint32_t n) { (void)a; memset(b, 0xFF, n); }
int EXTFLASH_Erase4K(uint32_t a) { (void)a; return -1; }
int EXTFLASH_Program(uint32_t a, const uint8_t *b, uint32_t n) { (void)a; (void)b; (void)n; return -1; }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL (id %04X): ", chip_id); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* where r = v was written, from entry `from` on; -1: nowhere */
static int find(int from, uint8_t r, uint16_t v)
{
	for (unsigned i = (unsigned)from; i < n_log; i++)
		if (log_[i].r == r && log_[i].v == v)
			return (int)i;
	return -1;
}
static int count(uint8_t r, uint16_t v)
{
	int n = 0;
	for (unsigned i = 0; i < n_log; i++)
		n += log_[i].r == r && log_[i].v == v;
	return n;
}

static void run(uint16_t id, uint32_t f, bool b29)
{
	static uint8_t cal[CALIB_LEN];
	bool uhf = f > 30000000u;
	uint16_t pa;
	int on, p, sw;

	chip_id = id;
	memset(regs, 0, sizeof regs);
	regs[0] = id; regs[0x40] = 0x3000; regs[0x52] = 0xE28F;
	n_log = 0;
	memset(cal, 0xFF, sizeof cal);
	memset(cal, 0x60, 0x100);
	cal[0x210] = 0x2A;                   /* bit 5 set: only a 6-bit mic gain keeps it */
	cal[0x211] = 0x4A; cal[0x212] = 0x33;
	CALIB_Set(cal);
	BK4819_Init();
	CHECK(gBk4829 == b29 && gBk4819Id == id, "chip found: %d", gBk4829);
	CHECK(regs[0x10] == (b29 ? 0x0318 : 0x007A) && regs[0x13] == (b29 ? 0x03DE : 0x03BE), "gain table");
	CHECK(regs[0x40] == (b29 ? 0x350A : 0x34D2), "deviation %04X", regs[0x40]);
	CHECK(regs[0x09] == (b29 ? 0 : 0xF09F), "AGC table");
	RADIO_Init();
	gVfo.freq = f;
	gVfo.mod = MOD_FM;
	gVfo.squelch = 3;
	gVfo.power = POWER_LOW;
	gVfo.tx_tone = gVfo.rx_tone = 0;
	RADIO_Apply();
	CHECK(regs[0x30] == 0xBFF1 && regs[0x37] == gVariant.reg37, "receive on");
	CHECK(regs[0x36] == (b29 ? 0x0022 : 0x007F), "REG_36 on receive %04X", regs[0x36]);
	CHECK(regs[0x47] == (b29 ? 0x6042 : 0x6040), "audio muted %04X", regs[0x47]);
	CHECK((count(0x30, 0x0200) > 0) == b29, "REG_30 over 0x0200");

	/* key down */
	n_log = 0;
	CHECK(RADIO_StartTx(), "transmit starts");
	pa = (uint16_t)(CALIB_PaBias(f, POWER_LOW) << 8 | 0xD7);
	on = find(0, 0x30, 0xC1FE); p = find(0, 0x36, pa);
	sw = find(on < 0 ? 0 : on, 0x33, regs[0x33]);
	CHECK(on >= 0 && p > on, "power after the carrier (%d, %d)", on, p);
	CHECK((regs[0x33] & 0x18) == (uhf ? 0x10 : 0x08), "transmit switch %04X", regs[0x33]);
	CHECK((regs[0x7D] & 0x3F) == (b29 || gVariant.mic_mask == 0x3F ? 0x2A : 0x0A) || gVariant.mic_mask == 0x1F, "mic gain %04X", regs[0x7D]);
	CHECK(!amp && led_tx, "speaker off, LED on");
	if (b29) {
		CHECK(find(on, 0xFF, 10) > on && find(on, 0xFF, 10) < p, "10 ms before the power");
		CHECK(sw > p, "the switch after the power (%d, %d)", sw, p);
		for (int i = 0; i < p; i++)
			CHECK(log_[i].r != 0x33 || !(log_[i].v & 0x18), "no transmit switch before the power");
		CHECK(regs[0x52] == 0x028F, "tail bits %04X", regs[0x52]);
		for (unsigned i = 0; i < n_log; i++)
			CHECK(log_[i].r != 0x50, "REG_50 left alone");
	} else {
		CHECK(regs[0x52] == 0x028F && regs[0x50] == 0x3B20, "as it was: REG_52, REG_50");
		CHECK(find(0, 0xFF, 10) < 0, "as it was: no wait");
	}

	/* a beep over the air, as the roger and talk permit tones are sent */
	n_log = 0;
	CHECK(RADIO_TxBeep(1000), "tone");
	CHECK(regs[0x30] == 0xC3FA && regs[0x71] == 10324, "tone 1 on the air: %04X %u", regs[0x30], regs[0x71]);
	CHECK(regs[0x70] == (b29 ? 0xBC00 : 0xE0E0), "tone generator %04X", regs[0x70]);
	CHECK((find(0, 0x30, 0) >= 0) == !b29, "carrier kept");
	CHECK(amp && led_rx == gVariant.pb9_speaker, "heard here too: PB8 %d PB9 %d", amp, led_rx);
	CHECK(regs[0x47] == (b29 ? 0x6342 : 0x6140) && regs[0x48] == (b29 ? 0xB0A3 : 0xB8A2), "heard here: %04X %04X", regs[0x47], regs[0x48]);
	RADIO_TxBeep(0);
	CHECK(regs[0x71] == 0, "a rest");
	RADIO_TxToneOff();
	CHECK(regs[0x30] == 0xC1FE && regs[0x70] == 0 && regs[0x71] == 0 && !amp, "voice again");
	CHECK(regs[0x36] == pa, "the power as before");
	n_log = 0;
	RADIO_Roger();
	on = find(0, 0x71, 10324);
	CHECK(on > 0 && (find(0, 0xFF, 50) >= 0 && find(0, 0xFF, 50) < on) == (gVariant.amp_ms != 0), "the speaker awake before the roger");
	CHECK(regs[0x47] == (b29 ? 0x6042 : 0x6040) && !amp, "quiet again");

	/* key up */
	n_log = 0;
	RADIO_EndTx();
	p = find(0, 0x36, 0x007F);
	CHECK(p >= 0 && p < find(0, 0x30, 0xBFF1), "power off before receive");
	if (b29)
		CHECK(find(p, 0x30, 0) > p && find(p, 0x30, 0) < find(p, 0x33, regs[0x33]), "carrier off before the switch goes back");
	CHECK(regs[0x30] == 0xBFF1 && !(regs[0x33] & 0x18) && !led_tx, "back on receive");
	CHECK(regs[0x36] == (b29 ? 0x0022 : 0x007F), "REG_36 after transmit %04X", regs[0x36]);
}

/* a beep or the FM radio: PB8, and PB9 with it on NRFB; the RX LED by itself as ever */
static void speaker(void)
{
	bool s = gVariant.pb9_speaker;

	IO_Init();
	IO_Amp(AUDIO_BEEP, true);
	CHECK(amp && led_rx == s, "beep");
	IO_LedRx(true);
	IO_Amp(AUDIO_BEEP, false);
	CHECK(!amp && led_rx, "the LED stays");
	IO_Amp(AUDIO_FM, true);
	IO_LedRx(false);
	CHECK(amp && led_rx == s, "a sound goes on after the LED");
	IO_Amp(AUDIO_FM, false);
	CHECK(!amp && !led_rx, "all off");
}

/* a GMRS repeater: received on 462.650 MHz, sent on 467.650 with a tone, and back. The frequency must be in the chip
 * before the carrier goes on (REG_30, which makes it calibrate), and nothing may put the other one back meanwhile. */
static void repeater(uint16_t id)
{
	static uint8_t cal[CALIB_LEN];
	const uint32_t rx = 46265000u, tx = 46765000u;
	int f, on;

	chip_id = id;
	memset(regs, 0, sizeof regs);
	regs[0] = id; regs[0x40] = 0x3000; regs[0x52] = 0xE28F;
	memset(cal, 0x60, sizeof cal);
	cal[0x211] = 0x4A;
	CALIB_Set(cal);
	BK4819_Init();
	RADIO_Init();
	TXLOCK_Set(TXL_LOCAL, REGION_US);
	gVfo.freq = rx;
	gVfo.tx_freq = tx;
	gVfo.mod = MOD_FM;
	gVfo.power = POWER_LOW;
	gVfo.rx_tone = 0;
	gVfo.tx_tone = 1413;                 /* 141.3 Hz */
	RADIO_Apply();
	CHECK((regs[0x38] | (uint32_t)regs[0x39] << 16) == rx && regs[0x51] == 0, "repeater: receive");
	n_log = 0;
	CHECK(RADIO_StartTx(), "repeater: refused: %s", RADIO_TxRefusal());
	f = find(0, 0x39, (uint16_t)(tx >> 16));
	on = find(0, 0x30, 0xC1FE);
	CHECK(f >= 0 && on > f && find(0, 0x38, (uint16_t)tx) < on, "repeater: the frequency before the carrier");
	CHECK(regs[0x51] == 0x904A && find(0, 0x07, 2917) >= 0, "repeater: its tone %04X", regs[0x51]);
	RADIO_TxBeep(1000);
	RADIO_TxToneOff();
	RADIO_Tick();
	RADIO_Apply();
	RADIO_Beep(1000, 40);
	CHECK((regs[0x38] | (uint32_t)regs[0x39] << 16) == tx, "repeater: still on its input");
	CHECK(regs[0x51] == 0x904A && regs[0x30] == 0xC1FE, "repeater: still with its tone");
	RADIO_EndTx();
	CHECK((regs[0x38] | (uint32_t)regs[0x39] << 16) == rx && regs[0x51] == 0, "repeater: listening again");

	/* DCS, normal and inverted (315, as a repeater here wants it): a BK4829 sends it with REG_51 bit 13 the other way
	 * round, and listens as a BK4819 does */
	for (int inv = 0; inv < 2; inv++) {
		uint16_t n = (uint16_t)(54 + 105 * inv), on51 = (uint16_t)((inv != gBk4829 ? 0xA000 : 0x8000) | 0x60);
		CHECK(TONE_DcsCode(n) == 0315, "the test's code");
		gVfo.rx_tone = gVfo.tx_tone = n;
		RADIO_Apply();
		CHECK(regs[0x51] == ((inv ? 0xA000 : 0x8000) | 0x60), "DCS %d: receive %04X", inv, regs[0x51]);
		n_log = 0;
		CHECK(RADIO_StartTx(), "DCS: transmit starts");
		CHECK(regs[0x51] == on51, "DCS %d: sent %04X", inv, regs[0x51]);
		CHECK(find(0, 0x07, 2775) >= 0 && find(0, 0x08, (uint16_t)(TONE_Golay(0315) & 0xFFF)) >= 0, "DCS: the code");
		RADIO_TxBeep(1000);
		RADIO_TxToneOff();
		CHECK(regs[0x51] == on51, "DCS: kept through a beep");
		RADIO_EndTx();
		CHECK(regs[0x51] == ((inv ? 0xA000 : 0x8000) | 0x60), "DCS %d: receive again %04X", inv, regs[0x51]);
	}
	gVfo.tx_freq = 0;
	gVfo.tx_tone = gVfo.rx_tone = 0;
	TXLOCK_Set(TXL_HAM, REGION_US);
}

int main(void)
{
	bool nrfb = gVariant.bk4829;

	speaker();
	run(0x4829, 14552000u, nrfb);
	run(0x4829, 44600000u, nrfb);
	run(0x4819, 14552000u, false);
	run(0x4819, 44600000u, false);
	run(0x0000, 44600000u, false);
	repeater(0x4829);
	repeater(0x4819);
	printf("bk4829_host (%s): %s\n", gVariant.target, fails ? "FAILED" : "all passed");
	return fails != 0;
}
