#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {NOP, NOP, NOP, 6, 1, 2, 3, 4, 5},
	// Right SFP port
	.sds_settings[0].usage = SDS_SFP,
	.sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO50_I2C_SCL2_UART1_TX,
	.sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA, // none found: GPIO51 never changes, GPIO9/10 are this cage's LED pads
	.sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.i2c = I2CBUS( GPIO41_I2C_SDA3_MDIO1, GPIO40_I2C_SCL3_MDC1 ),
	// Left SFP port
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO30_ACL_BIT3_EN,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO37,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
	.reset_pin = GPIO54_ACL_BIT2_EN,		// verified: GPIO 1 bit 22 low = button pressed
	.high_leds = { .mux = LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1 },
	.led_sets = {
		{ /* RJ45: Amber */
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			LEDS_2G5 | LEDS_LINK,
			/* Green */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK,
			0,
		}, { /* SFP PORT: SINGLE GREEN LED */
			LEDS_10G | LEDS_5G | LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			LEDS_10G | LEDS_LINK,
			LEDS_5G | LEDS_2G5 | LEDS_1G | LEDS_LINK,
			0,
		},
	},
	/* LED pad mux: value = logical_port * 4 + led_id, 0x3f = unused
	 * pads 12-23: copper ports 4-7 (known good)
	 * pads 24-27: port 8 = left cage (link seen on pads 25/26)
	 * pads 8-11:  port 3 = right cage
	 * (Hasivo had ports 3 and 8 the other way round on these pads) - physical SFP LEDs unverified */
	.led_mux_custom = 1,
	.led_mux = {
		0x3f, 0x3f, 0x3f, 0x3f, 0x3f,
		0x3f, 0x3f, 0x3f, 0x23, 0x0c,
		0x0d, 0x0e, 0x10, 0x11, 0x12,
		0x14, 0x15, 0x16, 0x18, 0x19,
		0x1a, 0x1c, 0x1d, 0x1e, 0x20,
		0x21, 0x22, 0x0f
	},
};

MACHINE_CUSTOM_INIT(
	// The power LED on pad 28 (SYS LED) is wired active-high; the chip defaults
	// to active-low, so SYS_LED_ON would show as off. Flip pad 28's polarity.
	reg_bit_clear(RTL837X_REG_LED_GLB_ACTIVE, 28);
)
