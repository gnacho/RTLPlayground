#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

__code const struct machine machine = {
        MACHINE_COMMON_SETTING,
        .log_to_phys_port = {NOP, NOP, NOP, 5, 1, 2, 3, 4, 6},
        // Left SFP
        .sds_settings[0].usage = SDS_SFP,
        .sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO37,
        .sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA,
        .sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
        .sds_settings[0].sds_settings_t.sfp.i2c = I2CBUS( GPIO41_I2C_SDA3_MDIO1, GPIO40_I2C_SCL3_MDC1 ),
        // Right SFP
        .sds_settings[1].usage = SDS_SFP,
        .sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO38,
        .sds_settings[1].sds_settings_t.sfp.pin_los = GPIO_NA,
        .sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
        .sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
        .reset_pin = GPIO48_I2C_SCL1,
        .high_leds = { .mux = LED_28_SYS | LED_29, .enable = LED_27 | LED_28_SYS | LED_29 },
        .port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1 },
        .led_sets = {
                { /* RJ45: Green */
                        LEDS_2G5 | LEDS_LINK | LEDS_ACT,
                        /* Amber */
                        LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
                        0,
                        0
                },
                { /* SFP: Green */
                        LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_LINK | LEDS_ACT,
                        /* Blue */
                        LEDS_10G | LEDS_LINK | LEDS_ACT,
                        0,
                        0
                },
        },

        .led_mux_custom = 1,
        .led_mux = {
                0x00, 0x01, 0x04, 0x05, 0x08,
                0x09, 0x0c, 0x3f, 0x0d, 0x10,
                0x11, 0x3f, 0x14, 0x3f, 0x3f,
                0x15, 0x3f, 0x3f, 0x18, 0x3f,
                0x3f, 0x19, 0x3f, 0x3f, 0x1c,
                0x1d, 0x20, 0x21
        },
        .mac_flash_offset = 0x1FC000,
};

MACHINE_CUSTOM_INIT(
	// Stock LED_MODE: [8:5]=1, [12:9]=2 (leds_setup hard-codes 5/3); same as clearing bits 7 and 9
	reg_bit_set(RTL837X_REG_LED_MODE, 17);
	reg_bit_clear(RTL837X_REG_LED_MODE, 9);
	reg_bit_clear(RTL837X_REG_LED_MODE, 7);

	// Stock LED_GLB_IO_EN [27:0] = 0x0f249740: enable LED pins 6, 8, 9, 10, 12, 15, 18, 21, 24-27
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 6);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 8);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 9);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 10);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 12);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 15);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 18);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 21);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 24);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 25);
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 26);
)
