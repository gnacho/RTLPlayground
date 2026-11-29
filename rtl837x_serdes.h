#ifndef _RTL837X_SERDES_H_
#define _RTL837X_SERDES_H_

#include <stdbool.h>

#define SDS_PAGE_CTRL00  0x00
#define SDS_REG_CTRL00_REG00     0x00
#define SDS_REG_CTRL00_REG02     0x02
 #define SDS_CTRL00_REG02_XSG_SP_SDS_FRC_AN    BITU16(8)
 #define SDS_CTRL00_REG02_XSG_SP_SDS_FRC_AN_EN BITU16(9)
#define SDS_REG_CTRL00_REG04     0x04

#define SDS_PAGE_FRC 0x20
#define SDS_REG_FRC 0x00
#define SDS_FRC_RX_EN_ON_MASK    BITU16(4)
#define SDS_FRC_RX_EN_VAL_MASK   BITU16(5)
#define SDS_FRC_PDOWN_ON_MASK    BITU16(6)
#define SDS_FRC_PDOWN_VAL_MASK   BITU16(7)
#define SDS_FRC_CMU_EN_ON_MASK   BITU16(10)
#define SDS_FRC_CMU_EN_VAL_MASK  BITU16(11)

#define SDS_PAGE_CTRL01             0x01
#define SDS_REG_CTRL01_XSG_STS      0x1d 
#define SDS_CTRL01_XSG_STS_SYNC_OK   BITU16(0)
#define SDS_CTRL01_XSG_STS_LINK_OK   BITU16(4)
#define SDS_CTRL01_XSG_STS_SIG_OK    BITU16(8)

#define SDS_PAGE_CTRL02       0x02
#define SDS_REG_CTRL02_XSG_AN   0x04
 #define SDS_CTRL02_XSG_AN_10_100_AsymmetricPause_MASK BITU16(11)
 #define SDS_CTRL02_XSG_AN_10_100_Pause_MASK           BITU16(10)
 #define SDS_CTRL02_XSG_AN_1G_AsymmetricPause_MASK BITU16(8)
 #define SDS_CTRL02_XSG_AN_1G_Pause_MASK           BITU16(7)
 #define SDS_CTRL02_XSG_AN_1G_HalfDuplex_MASK      BITU16(6)
 #define SDS_CTRL02_XSG_AN_1G_FullDuplex_MASK      BITU16(5)

#define SDS_PAGE_CTRL05             0x05
#define SDS_REG_CTRL05_10GR_STS     0x00
#define SDS_CTRL05_10GR_STS_SYNC_OK   BITU16(0)
#define SDS_CTRL05_10GR_STS_HI_BER    BITU16(1)
#define SDS_CTRL05_10GR_STS_LINK_OK   BITU16(12)

#define SDS_PAGE_NWAY_AN   0x07
#define SDS_REG_NWAY_AN    17

#define SDS_PAGE_CTRL1F       0x1f
#define SDS_REG_CTRL1F_REG00  0x00
#define SDS_REG_CTRL1F_REG05  0x05
#define SDS_REG_CTRL1F_10GR_AN  0x0B
#define SDS_CTRL1F_10GR_AN_Pause_MASK     BITU16(2)
#define SDS_CTRL1F_10GR_AN_AsymmetricPause_MASK  BITU16(3)

/*
 * 5 Bits each give the state of the 2 SerDes of the RTL8372
 * Values are:
 * Added names from linux kernel, see also https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git/tree/include/linux/phy.h
 */
enum sds_modes
{
	// PHY_INTERFACE_MODE_10G_QXGMII
	// Also used to interface with RTL8224
    SDS_10G_QXGMII = 0x00,
	// PHY_INTERFACE_MODE_USXGMII
    SDS_10G_USXGMII = 0x0D,
	// PHY_INTERFACE_MODE_10GBASER
    SDS_10GBASER = 0x1A,
	// No equvilent in the linux kernel.
	// They seems to use PHY_INTERFACE_MODE_2500BASEX.
    SDS_2G5_SGMII = 0x12,
	// PHY_INTERFACE_MODE_2500BASEX
    SDS_2500BASEX = 0x16,
	// PHY_INTERFACE_MODE_SGMII
    SDS_SGMII = 0x02,
	// PHY_INTERFACE_MODE_1000BASEX
    SDS_1000BASEX = 0x04,
	// PHY_INTERFACE_MODE_100BASEX
    SDS_100FX = 0x05,
    SDS_OFF = 0x1F,
};

void sds_pcs_config(uint8_t sds, __xdata enum sds_modes interface, __xdata bool en_inband) __banked;

#endif


