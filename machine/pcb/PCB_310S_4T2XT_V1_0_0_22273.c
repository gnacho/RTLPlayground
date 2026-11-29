#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"
#include "rtl837x_phy.h"

__code const struct phy_settings_rtl8261be rtl8261be_settings = {
	.serdes_hso_inv = false,
	.serdes_hsi_inv = true,
};

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {NOP, NOP, NOP, 5, 1, 2, 3, 4, 6},
    // Left port
    .sds_settings[0].usage = SDS_EPHY,
    .sds_settings[0].sds_settings_t.ephy.type = RTL8261BE,
    .sds_settings[0].sds_settings_t.ephy.phy_addr = 3,
    .sds_settings[0].sds_settings_t.ephy.reset_pin = GPIO_NA,
	.sds_settings[0].sds_settings_t.ephy.settings = ((const __code void *)(&rtl8261be_settings)),
    // Right port
    .sds_settings[1].usage = SDS_EPHY,
    .sds_settings[1].sds_settings_t.ephy.type = RTL8261BE,
    .sds_settings[1].sds_settings_t.ephy.phy_addr = 8,
    .sds_settings[1].sds_settings_t.ephy.reset_pin = GPIO_NA,
	.sds_settings[1].sds_settings_t.ephy.settings = ((const __code void *)(&rtl8261be_settings)),
	.reset_pin = GPIO48_I2C_SCL1,
	.high_leds = { .mux = LED_28_SYS | LED_29, .enable = LED_27 | LED_28_SYS | LED_29 },
	.led_mux_custom = 1,
	.led_mux = {
		0x00, 0x01, 0x04, 0x05, 0x08, // 65e0
		0x09, 0x0c, 0x3f, 0x0d, 0x10, // 65e4
		0x11, 0x0e, 0x14, 0x11, 0x12, // 65e8
		0x15, 0x15, 0x16, 0x18, 0x19, // 65ec
		0x1a, 0x19, 0x1d, 0x1e, 0x1c, // 65f0
		0x1d, 0x20, 0x21
	},
	.port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1},
	.led_sets = {
		{ /* RJ45: Green */
			LEDS_2G5 | LEDS_LINK | LEDS_ACT,
			/* Orange */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			LEDS_DUPLEX,
			LEDS_2G5 | LEDS_LINK | LEDS_ACT
		}, { /* RJ45_10g: Orange */
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_LINK | LEDS_ACT,
			/* Green */
			LEDS_LINK | LEDS_ACT | LEDS_10G | LEDS_5G,
			LEDS_2G5 | LEDS_LINK,
			LEDS_COL | LEDS_DUPLEX
		}
	},
};

MACHINE_CUSTOM_INIT(
	// For this device, the reset value of RTL837X_PIN_MUX_0 is 0x30000000,
	// which would disables all LEDS, enable them manually:
	REG_SET(RTL837X_PIN_MUX_0, 0x30db68bf);
)
