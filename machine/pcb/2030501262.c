#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"

/*
 * Mercusys MS108GS-M2 (PCB 2030501262, platform NY2140 14084), 8x 2.5G RJ45.
 *
 * The stock firmware is unmanaged: no web UI and no management of any kind,
 * so the only way in is a SOIC-8 clip on the 2 MB flash (U35, solder side).
 *
 * Taken from the stock dump and checked against the running hardware:
 * - RTL8224 reset on GPIO37: stock drives GPIO_32_63_DIRECTION=0x20 and
 *   toggles GPIO_32_63_OUTPUT 0 -> 0x20, same as the TP-Link TL-SG108S-M2
 *   board (2000000873) which shares this platform.
 * - The flash carries no factory MAC: 0x1FC000 is all 0xFF, so the firmware
 *   derives one from the chip UUID.
 * - All eight copper PHYs answer on MDIO with the RTL8224 PHY ID 0x001ccad0.
 *   MDIO address n drives front port n+1.
 * - PIN_MUX_0 reads 0x28000000 and LED_GLB_IO_EN reads 0x20000000 in the
 *   stock firmware, which is why only the power LED is driven by default.
 *   The port LEDs hang from the switch LED matrix and need the GLB mux table
 *   below plus a wider LED_GLB_IO_EN mask; the pin mapping is the one used by
 *   the TP-Link TL-SG108S-M2 and was validated on this board.
 *
 * Port LEDs: one LED per port, lit while the port has link (verified on
 * hardware with 2.5G, 1G and 100M peers).
 */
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
			/* Right LED: 1G/100M/10M link and activity */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			/* Left LED: 2.5G link and activity */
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
