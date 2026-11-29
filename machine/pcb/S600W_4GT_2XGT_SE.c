#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"
#include "rtl837x_phy.h"

__code const struct phy_settings_rtl8261be rtl8261be_settings = {
	.serdes_hso_inv = true,
	.serdes_hsi_inv = false,
};

__code const struct machine machine = {
    MACHINE_COMMON_SETTING,
    .mac_flash_offset = 0x1FC000,
    .log_to_phys_port = {NOP, NOP, NOP, 6, 1, 2, 3, 4, 5},
    // Left port
    .sds_settings[0] = EPHY_RTL8261BE(PHY_ADDR_RTL8261BE_MAC3_DEFAULT, GPIO_NA, rtl8261be_settings),
    // Right port
    .sds_settings[1] = EPHY_RTL8261BE(PHY_ADDR_RTL8261BE_MAC8_DEFAULT, GPIO_NA, rtl8261be_settings),
    .reset_pin = GPIO54_ACL_BIT2_EN,
    .high_leds = { .mux = LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
    .port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1 },
    .led_sets = {
        { /* RJ45: Yellow */
            LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
            /* Green */
            LEDS_2G5 | LEDS_LINK,
            /* Orange */
            LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK,
            0,
        }, { /* RJ45_10G: Yellow */
            LEDS_10G | LEDS_5G | LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
            /* Green */
            LEDS_10G | LEDS_LINK, // Green
            /* Orange */
            LEDS_5G | LEDS_2G5 | LEDS_LINK,
            0,
        },
    },
    .led_mux_custom = 1,
    .led_mux = {
        0x3f, 0x3f, 0x3f, 0x3f, 0x3f,
        0x3f, 0x3f, 0x3f, 0x0f, 0x20,
        0x21, 0x22, 0x10, 0x11, 0x12,
        0x14, 0x15, 0x16, 0x18, 0x19,
        0x1a, 0x1c, 0x1d, 0x1e, 0x0c,
        0x0d, 0x0e, 0x23
    },
};
