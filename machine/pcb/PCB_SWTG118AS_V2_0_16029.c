#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"


__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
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
	.high_leds = { .mux = LED_27 | LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 1},
	.led_sets = {
		{ /* RJ45: Green */
			LEDS_2G5 | LEDS_LINK | LEDS_ACT,
			0,
			/* Amber */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			0
		}, { /* SFP PORT: SINGLE GREEN LED */
			LEDS_10G | LEDS_5G | LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_LINK | LEDS_ACT,
			0,
			0,
			0
		},
	},
};
