#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, 9},
	// RTL8224
	.sds_settings[0].usage = SDS_EPHY,
	.sds_settings[0].sds_settings_t.ephy.type = RTL8224,
	.sds_settings[0].sds_settings_t.ephy.phy_addr = 0,
	.sds_settings[0].sds_settings_t.ephy.reset_pin = GPIO_NA,
	// SFP-PORT
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO30_ACL_BIT3_EN,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO37,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
	.reset_pin = GPIO54_ACL_BIT2_EN,
	.high_leds = { .mux = LED_27 | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 1 },
	.led_sets = {
		{   /* RJ45 Right Green */
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			/* Left Orange */
			LEDS_2G5 | LEDS_LINK,
			/* Left Green */
			LEDS_1G | LEDS_LINK,
			0,
		}, { /* SFP port Single Green LED */
			LEDS_2G5 | LEDS_TWO_PAIR_1G | LEDS_1G | LEDS_500M | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT | LEDS_10G | LEDS_TWO_PAIR_5G | LEDS_5G | LEDS_TWO_PAIR_2G5,
			/* LED1: D23 LED on PCB */
			LEDS_1G | LEDS_LINK,
			/* LED2: D22 LED on PCB */
			LEDS_2G5 | LEDS_LINK,
			/* LED3: Unused */
			LEDS_COL | LEDS_DUPLEX,
		}, { /* Set 2: Unused, but set to same things as stock firmware for consistency */
			LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			LEDS_1G | LEDS_LINK | LEDS_ACT,
			LEDS_2G5 | LEDS_LINK | LEDS_ACT | LEDS_5G,
			LEDS_10G | LEDS_ACT | LEDS_LINK,
		}, { /* Set 3: Unused, but set to same things as stock firmware for consistency */
			LEDS_TX,
			LEDS_RX,
			LEDS_2G5 | LEDS_TWO_PAIR_1G | LEDS_1G | LEDS_500M | LEDS_100M | LEDS_10M | LEDS_ACT | LEDS_10G | LEDS_TWO_PAIR_5G | LEDS_5G | LEDS_TWO_PAIR_2G5,
			LEDS_2G5 | LEDS_TWO_PAIR_1G | LEDS_1G | LEDS_500M | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_10G | LEDS_TWO_PAIR_5G | LEDS_5G | LEDS_TWO_PAIR_2G5,
		},
	},
};
