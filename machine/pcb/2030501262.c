#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"

/*
 * Mercusys MS108GS-M2 (PCB 2030501262, platform NY2140 14084), 8x 2.5G RJ45.
 * The stock firmware is unmanaged, so the only way in is the SPI clamp.
 *
 * - RTL8224 reset on GPIO37, same as the TP-Link TL-SG108S-M2 (2000000873),
 *   which shares this platform.
 * - The flash carries no factory MAC (0x1FC000 is all 0xFF), so the firmware
 *   derives one from the chip UUID.
 * - All eight copper PHYs answer on MDIO with the RTL8224 PHY ID 0x001ccad0.
 *   MDIO address n drives front port n+1.
 * - The port LEDs need the LED sets below and a wider LED_GLB_IO_EN mask. The
 *   GLB mux stays at the chip defaults; the table used by the TP-Link sibling
 *   only lights two of the eight ports on this board.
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
};

MACHINE_CUSTOM_INIT(
	REG_SET(RTL837X_REG_LED_GLB_IO_EN, 0x7f24977fUL);
	REG_SET(RTL837X_REG_LED_RLDP_3, 0x0000000f);
)
