#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
	.flash_sio = 1,
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, NOP},
	.sds_settings[0] = EPHY_RTL8224(GPIO37),
	.sds_settings[1].usage = SDS_UNUSED,
	.reset_pin = GPIO_NA,
	.high_leds = { .mux = LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	.led_sets = {
		{
			/* RJ45: Green (Right LED) */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			/* Green (Left LED) */
			LEDS_2G5 | LEDS_LINK | LEDS_ACT,
			0,
			0
		},
	},
	.led_mux_custom = 1,
	.led_mux = {
		0x01, 0x00, 0x05, 0x04, 0x09, // Pins 0..4:   P1_R, P1_L, P2_R, P2_L, P3_R
		0x08, 0x0d, 0x3f, 0x0c, 0x11, // Pins 5..9:   P3_L, P4_R, -,    P4_L, P5_R
		0x10, 0x3f, 0x14, 0x3f, 0x3f, // Pins 10..14: P5_L, -,    P6_L, -,    -
		0x15, 0x3f, 0x3f, 0x19, 0x3f, // Pins 15..19: P6_R, -,    -,    P7_R, -
		0x3f, 0x18, 0x3f, 0x3f, 0x1d, // Pins 20..24: -,    P7_L, -,    -,    P8_R
		0x1c, 0x3f, 0x3f              // Pins 25..27: P8_L, -,    -
	},
};

MACHINE_CUSTOM_INIT(
	REG_SET(RTL837X_REG_LED_GLB_IO_EN, 0x7f24977fUL);
	REG_SET(RTL837X_REG_LED_RLDP_3, 0x0000000f);
)
