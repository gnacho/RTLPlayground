#ifndef _MACHINE_H_
#define _MACHINE_H_

#include <stdint.h>
#include <stdbool.h>
#include "rtl837x_serdes.h"

#define MACHINE_STR_HELPER(x)  #x
#define MACHINE_STR(x) MACHINE_STR_HELPER(x)

#ifndef MACHINE_PCB_NAME
#define MACHINE_PCB_NAME unknown
#endif
#define MACHINE_PCB_INFO MACHINE_STR(MACHINE_PCB_NAME)

// MDI pair polarity of the four internal PHYs, one argument per PHY (port 1
// first). An invalid argument is caught at compile time the same way I2CBUS()
// does it.
//
// A board that does not care leaves the field at zero, which means "not
// overridden" and keeps the reset default. The bit cannot simply default to
// MDI_DEFAULT in MACHINE_COMMON_SETTING because SDCC rejects a board that
// overrides an already specified initializer (error 203).
#define MDI_DEFAULT  0x0c
#define MDI_CFG_SET  0x10
#define MDI_STRAIGHT 0
#define MDI_SWAPPED  1
#define MDI_CFG_VALID(p) (0 * sizeof(char[((p) == MDI_STRAIGHT || (p) == MDI_SWAPPED) ? 1 : 0]))
#define MDI_CFG(p1, p2, p3, p4) \
	((uint8_t)(MDI_CFG_SET | (p1) | ((p2) << 1) | ((p3) << 2) | ((p4) << 3) | \
		   MDI_CFG_VALID(p1) | MDI_CFG_VALID(p2) | MDI_CFG_VALID(p3) | MDI_CFG_VALID(p4)))
// Register value to write: the configured polarity, or the reset default.
#define MDI_CFG_VALUE(cfg) ((cfg) ? (uint8_t)((cfg) & 0x0f) : MDI_DEFAULT)


// rtl8261_sds_inv flags, the RTL8261BE datasheet names
#define RTL8261_HSO_INV 0x80	// PHY to switch
#define RTL8261_HSI_INV 0x40	// switch to PHY

#ifndef MACHINE_CHIPSET
	#include "machine/default_machine.h"
#endif

#define RTL8370 0x70
#define RTL8372 0x72
#define RTL8373 0x73

#ifndef MACHINE_CHIPSET
#error "MACHINE_CHIPSET shall be defined by the selected PCB source or build"
#endif

#ifndef MACHINE_MIN_PORT
#if MACHINE_CHIPSET == RTL8372
#define MACHINE_MIN_PORT 3
#else
#define MACHINE_MIN_PORT 0
#endif
#endif

#ifndef MACHINE_MAX_PORT
#if MACHINE_CHIPSET == RTL8370
#define MACHINE_MAX_PORT 7
#else
#define MACHINE_MAX_PORT 8
#endif
#endif

#define MACHINE_PORT_VALID(p) \
	((uint8_t)((p) - MACHINE_MIN_PORT) <= (MACHINE_MAX_PORT - MACHINE_MIN_PORT))

// auto derive SOC_FAMILY
#define RTL836X 6
#define RTL837X 7

#ifdef SOC_FAMILY
#error "SOC_FAMILY can not be manually defined, shall be auto derived"
#endif
#if (MACHINE_CHIPSET == RTL8372) || (MACHINE_CHIPSET == RTL8373)
#define SOC_FAMILY RTL837X
#elif (MACHINE_CHIPSET == RTL8370 )
#define SOC_FAMILY RTL836X
#else
#error "Unsupported MACHINE_CHIPSET is specified!"
#endif

#define LED_27 1
// SYSTEM LED
#define LED_28_SYS 2
#define LED_29 4

struct high_leds {
	// Defines MUX and LED enabling for pins 27-29
	uint8_t mux : 3;
	uint8_t enable : 3;
	uint8_t reserved : 2;
};

// Port/Mac not used/connected,
#define NOP (0xFF)
#define IS_PHYS_PORT_INVALID(port) (port == NOP)

// SDSx in on PORT/MACx
#define MAC_SDS0 (3)
#define MAC_SDS1 (8)

enum sds_type {
	SDS_UNUSED = 0, 
	SDS_SFP,
	SDS_EPHY,
	SDS_FIXED_LINK,

	// Used as error code
	SDS_NOT_A_SDS_PORT = -1
};


// External PHY types.
enum phy_type {
	RTL8224,   // Default 4-port 2.5Gbit PHY which normally used with a RTL8373
	RTL8221B,  // 1-port 2.5Gbit PHY
	RTL8261BE, // 1-port  10gbit PHY
};

struct sfp_port
{
	uint8_t pin_detect; // gpio number 0-63, 0xFF = don't have it?
	uint8_t pin_los; // gpio number 0-63, 0xFF = don't have it?
	uint8_t pin_tx_disable; // gpio number 0-63, 0xFF = not present
	uint8_t i2c; // I2C-bus, use the I2C-BUS-macro.
};

struct ext_phy
{
	enum phy_type type;
	uint8_t phy_addr;
	uint8_t reset_pin;
	__code const void * settings; // Extra settings for the external PHY. Null means no settings.
};

struct fixed_link
{
	enum sds_modes mode;
};

struct sds_settings {
	enum sds_type usage;
	union {
		struct sfp_port sfp;
		struct ext_phy  ephy;
		struct fixed_link fl;
	} sds_settings_t;
};

struct machine {
	char machine_name[30];
	uint8_t isRTL8373;
	uint8_t log_to_phys_port[9];
	// sds_settings[0] is directly linked to MAC 3 / SDS0 (MAC_SDS0)
	// sds_settings[1] is directly linked to MAC 8 / SDS1 (MAC_SDS1)
	// sfp_port struct holds the settings for the devices connected to the SDSx-port.
	// - In case of 
	//   - SFP-CAGE use struct sfp_port.
	//   - External PHY, MDIO-address, max-linkspeed etc, use struct ext_phy.
	//   - Fixed-link, linkspeed, use struct fixed_link.
	struct sds_settings sds_settings[2];
	uint8_t reset_pin;
	struct high_leds high_leds;
	// Defines which led-set (0-3) will be used for given logical port
	// led-set is physical group of LEDs that can be configured to show different port status combinations (see port_led_set below)
	uint8_t port_led_set[9];
	// Defines led-set configuration, applied to all ports using particular led-set
	// Each led-set can have 4 different hardware LED configurations. Which one should be used, depends how LED is wired on the board
	// See stock RTL837X_REG_LED3_2_SETx and RTL837X_REG_LED1_0_SETx registers for reference configuration
	uint32_t led_sets[4][4];
	uint8_t led_mux_custom;
	uint8_t led_mux[28];
	uint32_t mac_flash_offset;
	// Read the flash with single-IO (CMD_FREAD) instead of DIO for MMIO/code
	// fetch. Set for boards whose flash chip is not usable in DIO mode, which
	// shows up as a board that does not boot at all, garbled console output or
	// random resets. Costs management-plane speed only, the ASIC keeps
	// forwarding in hardware.
	uint8_t flash_sio;
	// Copper PHY MDI pair polarity, built with MDI_CFG(). Zero means "not
	// overridden" and keeps the reset default, which every board without
	// mirrored pairs relies on.
	uint8_t mdi_cfg;
};

struct machine_runtime
{
	uint8_t isRTL8373 : 1;
	uint8_t isN : 1;
};

#define EPHY_RTL8224(pin_reset)           \
    {                                     \
        .usage = SDS_EPHY,                \
        .sds_settings_t = {               \
            .ephy = {                     \
                .type      = RTL8224,     \
                .phy_addr  = 0,       	  \
				.reset_pin = (pin_reset)  \
            }                             \
        }                                 \
    }

// Datasheet say if the PHY_AD[3] are pulled down the phy_addr is forced to 1.
// But the phy don't reply on 1, so it is really zero.
// Note: that force the hardware address to non-zero, phy replies fine on that address.
//       But also to zero, because it supports zero as a boardcast address.
//       This can be disables via a sw-setting.
// 		 When hw-address = 0, then the phy still replies on 0 even when boardcast is disables.
//       When hw-address >= 0, only replies on 0 when boardcast-bit is enabled.
#define PHY_ADDR_RTL8221B_DEFAULT 0

#define EPHY_RTL8221B(phy_address, pin_reset)     \
    {                                             \
        .usage = SDS_EPHY,                        \
        .sds_settings_t = {                       \
            .ephy = {                             \
                .type      = RTL8221B,            \
                .phy_addr  = (phy_address),       \
                .reset_pin = (pin_reset)          \
            }                                     \
        }                                         \
	}

#define PHY_ADDR_RTL8261BE_MAC3_DEFAULT 0
#define PHY_ADDR_RTL8261BE_MAC8_DEFAULT 16

#define EPHY_RTL8261BE(phy_address, pin_reset, settings_ptr) \
    {                                             \
        .usage = SDS_EPHY,                        \
        .sds_settings_t = {                       \
            .ephy = {                             \
                .type      = RTL8261BE,           \
                .phy_addr  = (phy_address),       \
                .reset_pin = (pin_reset),         \
                .settings  = ((const __code void *)(&settings_ptr)) \
            }                                     \
        }                                         \
    }

#define FIXED_LINK(sds_mode)        \
    {                               \
        .usage = SDS_FIXED_LINK,    \
        .sds_settings_t = {         \
            .fl = {                 \
                .mode = (sds_mode), \
            }                       \
        }                           \
    }

void machine_custom_init(void) __banked;
int8_t phys_to_log_port(uint8_t phys_port);
bool is_slot_sfp(uint8_t slot);
int8_t port_to_sds(uint8_t log_port);
enum sds_type port_to_sds_usage(uint8_t log_port);

#endif
