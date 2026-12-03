/* Open-UV5R-Mini: speaker amplifier, LEDs and lamp. See driver/io.h. */
#include "driver/io.h"
#include "board.h"
#include "bsp/ac695n.h"
#include "driver/gpio.h"
#include "variant.h"

static uint8_t s_amp;
static bool s_lamp, s_led_rx;

/* PB9: the green RX LED. On NRFB it also switches the speaker, so it is on with every sound (the UV-5R_MINI_RADIO_MOD
 * project drives PB8, then PB9, and the other way round when off). Until 2026-12-03 only receive had it on, and beeps
 * and tones were a click on an NRFB radio. */
static void pb9(void)
{
	GPIO_Write(PIN_LED_RX, s_led_rx || (gVariant.pb9_speaker && s_amp));
}

void IO_Init(void)
{
	GPIO_ConfigOutput(PIN_SPEAKER_AMP, false);
	GPIO_ConfigOutput(PIN_LED_RX, false);
	GPIO_ConfigOutput(PIN_LAMP, false);
	IO_LedTx(false);
	s_amp = 0;
	s_lamp = s_led_rx = false;
}

void IO_Amp(uint8_t who, bool on)
{
	if (on)
		s_amp |= who;
	else
		s_amp &= (uint8_t)~who;
	if (!s_amp)
		pb9();
	GPIO_Write(PIN_SPEAKER_AMP, s_amp != 0);
	if (s_amp)
		pb9();
}

void IO_LedRx(bool on)
{
	s_led_rx = on;
	pb9();
}

/* PR0 through the power-domain port, as stock sub_01E5714E(0, on): output bit, then direction bit cleared. */
void IO_LedTx(bool on)
{
	uint8_t out = P33_Read(P33_PR_OUT);

	if (on)
		out |= 1u << LED_TX_PR_BIT;
	else
		out &= (uint8_t)~(1u << LED_TX_PR_BIT);
	P33_Write(P33_PR_OUT, out);
	P33_Write(P33_PR_DIR, P33_Read(P33_PR_DIR) & (uint8_t)~(1u << LED_TX_PR_BIT));
}

void IO_Lamp(bool on)
{
	s_lamp = on;
	GPIO_Write(PIN_LAMP, on);
}

bool IO_LampIsOn(void) { return s_lamp; }
