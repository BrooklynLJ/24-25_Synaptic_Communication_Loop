/****************************************************************************/
/**
*
* @author Isaac Towne, Rose-Hulman Institute of Technology
*
* @file marvellphy.h
*
* Date created: 5-14-25
* Date last modified: 5-28-25
*
* This file contains definitions for registers and different configurations
* for the Marvell 88E1518 PHY, which is only capable of copper communication.
* Also contains function prototypes for the Marvell 88E1518 PHY driver
*
*****************************************************************************/
#ifndef MARVELLPHY_H
#define MARVELLPHY_H

#include "xil_types.h"
#include "xemacps.h"

/************************** Constant Definitions ****************************/

/* GENERAL OPTION DEFINITIONS */

// Speed options
#define SPEED_1000MBPS  1000
#define SPEED_100MBPS   100
#define SPEED_10MBPS    10

// Duplex options
#define FULL_DUPLEX     1
#define HALF_DUPLEX     0

// LED options
#define LED0            0
#define LED1            1

// Link status options (shouldn't be equal to XST_SUCCESS or XST_FAILURE)
#define LINK_UP         3   
#define LINK_DOWN       2

/* GENERAL PAGE DEFINITIONS */

// While there are more pages, these are the only ones used by the driver
#define MARVELL_PAGE_0  0
#define MARVELL_PAGE_2  2
#define MARVELL_PAGE_3  3

/* GENERAL REGISTER DEFINITIONS */

// Regardless of the current page, Register 22 lets you change pages
#define MARVELL_CHANGE_PAGE_REG    0x0016

/* PAGE 0 REGISTER DEFINITIONS - COPPER REGISTERS */
#define MARVELL_CCR_REG    0x0000
#define MARVELL_CSR_REG    0x0001
#define MARVELL_CAAR_REG   0x0004
#define MARVELL_GCR_REG    0x0009
#define MARVELL_CSSR1_REG  0x0011

/* PAGE 2 REGISTER DEFINITIONS - MAC AND INTERFACE REGISTERS */
#define MARVELL_MSCR2_REG  0x0015

/* PAGE 3 REGISTER DEFINITIONS - LED[2:0] REGISTERS */
#define MARVELL_LFCR_REG   0x0010

/* PAGE 0, REGISTER 0 - COPPER CONTROL REGISTER (CCR) */
#define MARVELL_1000MBPS_MASK           0x0040
#define MARVELL_100MBPS_MASK            0x2000
#define MARVELL_10MBPS_MASK             0x0000
#define MARVELL_ALL_SPEEDS_MASK     (MARVELL_1000MBPS_MASK \
                                    | MARVELL_100MBPS_MASK \
                                    | MARVELL_10MBPS_MASK)

#define MARVELL_FULL_DUPLEX_MASK        0x0100
#define MARVELL_HALF_DUPLEX_MASK        0x0000

// AN is auto-negotiation, where connections will decide on a data speed
#define MARVELL_ENABLE_AN_MASK          0x1000
#define MARVELL_RESTART_AN_MASK         0x0200

// Most of the configurations set in pages 0, 2, 3, 5, and 7 (not all of which
// are useful for our purposes) require a software reset to take effect
#define MARVELL_SOFTWARE_RESET_MASK     0x8000

// Loopback means that data from the MAC will be looped back inside the PHY (this
// will break any established links with other devices)
#define MARVELL_LOOPBACK_ENABLE_MASK    0x4000

/* PAGE 0, REGISTER 1 - COPPER STATUS REGISTER (CSR) */
#define MARVELL_AN_COMPLETE_MASK        0x0020 // If auto-negotiation finished

#define MARVELL_LINK_UP_MASK            0x0004 // If a link has been established

/* PAGE 0, REGISTER 4 - COPPER AN ADVERTISEMENT REGISTER (CAAR) */
// Modify this register to change what protocols this device will say it can
// communiate with during auto-negotiation (FD = Full-Duplex, HD = Half-Duplex)
#define MARVELL_ADVERTISE_100BASETX_FD_MASK 0x0100
#define MARVELL_ADVERTISE_100BASETX_HD_MASK 0x0080
#define MARVELL_ADVERTISE_10BASETX_FD_MASK  0x0040
#define MARVELL_ADVERTISE_10BASETX_HD_MASK  0x0020
#define MARVELL_ALL_ADVERTISE_MASK      (MARVELL_ADVERTISE_100BASETX_FD_MASK \
                                        | MARVELL_ADVERTISE_100BASETX_HD_MASK \
                                        | MARVELL_ADVERTISE_10BASETX_FD_MASK \
                                        | MARVELL_ADVERTISE_10BASETX_HD_MASK)

/* PAGE 0, REGISTER 9 - 1000BASE-T CONTROL REGISTER (GCR) */
#define MARVELL_ADVERTISE_1000BASET_FD_MASK 0x0200
#define MARVELL_ADVERTISE_1000BASET_HD_MASK 0x0100
#define MARVELL_ALL_GIGABIT_ADVERTISE_MASK  (MARVELL_ADVERTISE_1000BASET_FD_MASK \
                                            | MARVELL_ADVERTISE_1000BASET_HD_MASK)

/* PAGE 0, REGISTER 17 - Copper Specific Status Register 1 (CSSR1) */
#define MARVELL_SPEED_DUPLEX_RESOLVED_MASK  0x0800 // If auto-negotiation finished

// If speed and duplex is resolved (use the above mask), these bits are valid with
// 00 = 10 Mbps, 01 = 100 Mbps, 10 = 1000 Mbps, 11 = Reserved
#define MARVELL_SPEED_STATUS_MASK       0xC000
#define MARVELL_RESOLVED_1000MBPS_MASK  0x8000
#define MARVELL_RESOLVED_100MBPS_MASK   0x4000
#define MARVELL_RESOLVED_10MBPS_MASK    0x0000

#define MARVELL_COPPER_LINK_UP_RT_MASK  0x0400 // Live status of the link

/* PAGE 2, REGISTER 21 - MAC SPECIFIC CONTROL REGISTER 2 (MSCR2) */
// The following masks are used to set the speed of the MAC interface during MAC-side
// loopback and MUST match the speed set in Page 0, Register 0
#define MARVELL_1000MBPS_LOOPBACK_MASK  MARVELL_1000MBPS_MASK
#define MARVELL_100MBPS_LOOPBACK_MASK    MARVELL_100MBPS_MASK
#define MARVELL_10MBPS_LOOPBACK_MASK    MARVELL_10MBPS_MASK
#define MARVELL_ALL_LOOPBACK_SPEEDS_MASK    (MARVELL_1000MBPS_LOOPBACK_MASK \
                                            | MARVELL_100MBPS_LOOPBACK_MASK \
                                            | MARVELL_10MBPS_LOOPBACK_MASK)

/* PAGE 3, REGISTER 16 - LED[2:0] FUNCTION CONTROL REGISTER (LFCR) */
// "ON" means the LED is on in that scenario, while "BLINK" means the LED
// blinks in that scenario. Otherwise, the LED is off

// LED[0] Options (Left RJ45 LED)
#define MARVELL_LED0_MASK                           0x000F // All control bits
#define MARVELL_LED0_LINK_ON_MASK                   0x0000
#define MARVELL_LED0_LINK_ON_ACTIVE_BLINK_MASK      0x0001

// For the LINK_SPEED_BLINK setting, the number of blinks indicates the speed
// of the established link, with three blinks indicating 1000 Mbps,
// 2 blinks indicating 100 Mbps, 1 blink indicating 10 Mbps, and no blinks indicating
// that no link has been established
#define MARVELL_LED0_LINK_SPEED_BLINK_MASK          0x0002

#define MARVELL_LED0_ACTIVE_ON_MASK                 0x0003
#define MARVELL_LED0_ACTIVE_BLINK_MASK              0x0004
#define MARVELL_LED0_TRANSMIT_ON_MASK               0x0005
#define MARVELL_LED0_COPPER_LINK_ON_MASK            0x0006
#define MARVELL_LED0_1000MBPS_LINK_ON_MASK          0x0007
#define MARVELL_LED0_FORCE_OFF_MASK                 0x0008
#define MARVELL_LED0_FORCE_ON_MASK                  0x0009
#define MARVELL_LED0_FORCE_BLINK_MASK               0x000B

// LED[1] Options (Right RJ45 LED)
#define MARVELL_LED1_MASK                           0x00F0 // All control bits
#define MARVELL_LED1_RECV_ON_MASK                   0x0000
#define MARVELL_LED1_LINK_ON_ACTIVE_BLINK_MASK      0x0010
#define MARVELL_LED1_LINK_ON_RECV_BLINK_MASK        0x0020
#define MARVELL_LED1_ACTIVE_ON_MASK                 0x0030
#define MARVELL_LED1_ACTIVE_BLINK_MASK              0x0040
#define MARVELL_LED1_100MBPS_OR_FIBER_LINK_ON_MASK  0x0050
#define MARVELL_LED1_1000_OR_100MBPS_LINK_ON_MASK   0x0060
#define MARVELL_LED1_100MBPS_LINK_ON_MASK           0x0070
#define MARVELL_LED1_FORCE_OFF_MASK                 0x0080
#define MARVELL_LED1_FORCE_ON_MASK                  0x0090
#define MARVELL_LED1_FORCE_BLINK_MASK               0x00B0

/************************** Variable Prototypes *****************************/

// Keeps track of the current page to prevent unnecessary page changes
extern u32 current_page; 

/************************** Function Prototypes *****************************/

int PhyPerformSoftwareReset(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyNegotiateAndLink(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhySetLEDBehavior(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 led_num, u32 setting);
int PhySetSpeedAndDuplex(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 speed, u32 duplex);
int PhyChangePage(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 dest_page);
int PhyGetRegData(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 page, u32 reg, u16 *data_ptr);
int PhyEnableAutonegotiation(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyDisableAutonegotiation(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyRestartAutonegotiation(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyEnableLoopback(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyDisableLoopback(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyGetNegotiatedSpeed(XEmacPs *EmacPsInstancePtr, u32 phyAddr);
int PhyGetLinkStatus(XEmacPs *EmacPsInstancePtr, u32 phyAddr);

#endif /* MARVELLPHY_H */