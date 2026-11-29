#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {NOP, NOP, NOP, 6, 1, 2, 3, 4, 5},
	// Right SFP port
	.sds_settings[0].usage = SDS_SFP,
	.sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO38,
	.sds_settings[0].sds_settings_t.sfp.pin_los = GPIO50_I2C_SCL2_UART1_TX,
	.sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO54_ACL_BIT2_EN,
	.sds_settings[0].sds_settings_t.sfp.i2c = I2CBUS( GPIO47_I2C_SDA0, GPIO46_I2C_SCL0 ),
	// Left SFP port
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO36_PWM_OUT,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO37,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO51_I2C_SDA2_UART1_RX,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO49_I2C_SDA1, GPIO48_I2C_SCL1 ),
	.reset_pin = GPIO_NA,
	.port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1},
	.led_sets = {
		{ /* RJ45 */
			0,
			/* Green */
			LEDS_2G5 | LEDS_LINK | LEDS_ACT,
			/* Amber */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			0
		}, { /* SFP PORT: SINGLE GREEN LED */
			0,
			0,
			LEDS_10G | LEDS_1G | LEDS_LINK | LEDS_ACT,
			0,
		},
	},
};
