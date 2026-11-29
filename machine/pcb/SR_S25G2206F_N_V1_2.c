#
#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {NOP, NOP, NOP, 6, 1, 2, 3, 4, 5},
	// Right SFP port (J2)
	.sds_settings[0].usage = SDS_SFP,
	.sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO37,
	.sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.i2c = I2CBUS( GPIO41_I2C_SDA3_MDIO1, GPIO40_I2C_SCL3_MDC1 ),
	// Left SFP port (J4)
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO38,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
	.reset_pin = GPIO30_ACL_BIT3_EN,
	.high_leds = { .mux = LED_27 | LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1},
  .led_sets = {
    { /* RJ45: Amber */
      LEDS_ACT | LEDS_LINK | LEDS_10M | LEDS_100M | LEDS_500M | LEDS_1G | LEDS_2G5,
      /* Green */
      LEDS_2G5 | LEDS_LINK,
      0,
      0 },
    { /* SFP PORT: SINGLE GREEN LED */
      LEDS_ACT | LEDS_LINK | LEDS_10M | LEDS_100M | LEDS_500M | LEDS_1G | LEDS_2G5 | LEDS_5G | LEDS_10G,
      LEDS_10G,
      0,
      0 },
  },
  .led_mux_custom = 1,
  .led_mux = {
    0x0c, 0x01, 0x04, 0x10, 0x11, 0x14, 0x14, 0x3f, 0x15, 0x10,
    0x18, 0x3f, 0x19, 0x3f, 0x3f, 0x15, 0x3f, 0x3f, 0x1c, 0x3f,
    0x3f, 0x1d, 0x3f, 0x3f, 0x1c, 0x20, 0x20, 0x21
  },
};

MACHINE_CUSTOM_INIT(

	// The LED pins for port 1 (pins 3, 4), the orange LED of port 2 (pin 6) and the
	// right SFP (pin 0) are disabled in LED_GLB_IO_EN after reset, enable them as stock does
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 0);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 3);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 4);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 6);
)