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
 * - PIN_MUX_0 reads 0x28000000 and LED_GLB_IO_EN reads 0x20000000, which is
 *   why only the power LED (LED_29) is driven.
 *
 * Known gap: the port LEDs stay dark. See doc/devices/2030501262.md for what
 * has been ruled out so far.
 */
__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
	.flash_sio = 1,
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, NOP},
	.sds_settings[0] = EPHY_RTL8224(GPIO37),
	.sds_settings[1].usage = SDS_UNUSED,
	.reset_pin = GPIO_NA,
	.high_leds = { .mux = LED_27 | LED_29, .enable = LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	.led_sets = {
		{
			/* Left LED: 2.5G link */
			LEDS_2G5 | LEDS_LINK,
			/* Right LED: 1G/100M/10M link */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK,
			0,
			0
		},
	},
};
