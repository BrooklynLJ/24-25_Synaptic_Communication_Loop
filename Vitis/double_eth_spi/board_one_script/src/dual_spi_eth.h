/******************************************************************************
* Copyright (C) 2010 - 2022 Xilinx, Inc.  All rights reserved.
* Copyright (C) 2022 - 2023 Advanced Micro Devices, Inc. All rights reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/

/****************************************************************************/
/**
*
* @file dual_spi_eth.h
*
* Defines common data types, prototypes, and includes the proper headers
* for use with the EMACPS example code residing in this directory.
*
* This file along with xemacps_example_util.c are utilized with the specific
* example code in the other source code files provided.
* These examples are designed to be compiled and utilized within the SDK
* standalone BSP development environment.
*
* Modifications by Isaac Towne, Rose-Hulman Institute of Technology
* Date last modified: 5/30/25
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who  Date     Changes
* ----- ---- -------- -------------------------------------------------------
* 1.00a wsy  01/10/10 First release
* 1.01a asa  02/27/12 Hash define added for EMACPS_SLCR_DIV_MASK.
* 1.05a asa  09/22/13 The EthernetFrame is made cache line aligned (32 bytes).
*					  Fix for CR #663885.
* 3.0   hk   02/20/15 Increase array sizes to add support for jumbo frames.
* 3.2   mus  02//16 Added support support to INTC controller
* 3.3   kpc  12/09/16 Fixed issue when -O2 is enabled
* 3.9   hk   01/23/19 Update versal emulation specific fixes.
*            03/20/19 Fix alignment pragmas for IAR compiler.
* </pre>
*
*****************************************************************************/
#ifndef XEMACPS_EXAMPLE_H
#define XEMACPS_EXAMPLE_H


/***************************** Include Files ********************************/

#include <stdio.h>
#include <stdlib.h>
#include "xparameters.h"
#include "xil_types.h"
#include "xil_assert.h"
#include "xil_io.h"
#include "xil_exception.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xemacps.h"		/* defines XEmacPs API */
#include "xgpio.h"
#include "xbram.h"
#include "xinterrupt_wrap.h"
#include "xspips.h"

#include "sleep.h"
#include "xparameters_ps.h"	/* defines XPAR values */
#include "xpseudo_asm.h"


/************************** Constant Definitions ****************************/

/* This section was given by Xilinx. Not all definitions are used. */
#define EMACPS_LOOPBACK_SPEED    100	/* 100Mbps */
#define EMACPS_LOOPBACK_SPEED_1G 1000	/* 1000Mbps */
#define EMACPS_PHY_DELAY_SEC     4	/* Amount of time to delay waiting on PHY to reset */
#define EMACPS_SLCR_DIV_MASK	0xFC0FC0FF

#define CSU_VERSION		0xFFCA0044
#define PLATFORM_MASK		0xF000
#define PLATFORM_SILICON	0x0000
#define VERSAL_VERSION		0xF11A0004
#define PLATFORM_MASK_VERSAL	0xF000000
#define PLATFORM_VERSALEMU	0x1000000
#define PLATFORM_VERSALSIL	0x0000000
/* End of aforementioned section */

// GPIO DEFINITIONS
#define OUTPUT  0x00000000  // Output mask
#define INPUT   0xFFFFFFFF  // Input mask

#define CHANNEL1    1       // GPIO Channel 1
#define CHANNEL2    2       // GPIO Channel 2

// Definitions for the ZedBoard's pushbuttons
#define PUSHBUTTONS_BASEADDR    XPAR_PUSHBUTTONS_BASEADDR // Base address
#define PUSHBUTTONS_INTR_CHANNEL    XGPIO_IR_CH1_MASK     // Interrupt channel

// Definitions for the ZedBoard's dipswitches
#define DIPSWITCHES_BASEADDR    XPAR_DIPSWITCHES_BASEADDR

// Definitions for the external button GPIO
#define EXTBUTTON_BASEADDR      XPAR_EXTBUTTON_BASEADDR // Base address
#define EXTBUTTON_INTR_CHANNEL    XGPIO_IR_CH1_MASK     // Interrupt channel
#define EXTBUTTON_INPUT_CHANNEL   CHANNEL1              // Which channel is inputs
#define EXTBUTTON_OUTPUT_CHANNEL  CHANNEL2              // Which channel is outputs

// Definitions for the ZedBoard's LEDs
#define LEDS_BASEADDR   XPAR_LEDS_BASEADDR  // Base address

// Definitions for the external SPI flags
#define SPI_FLAGS_BASEADDR    XPAR_SPI_FLAGS_BASEADDR   // Base address
#define SPI_MISO_INTR_CHANNEL   XGPIO_IR_CH1_MASK       // Interrupt channel for MISO flags
#define SPI_MOSI_INTR_CHANNEL   XGPIO_IR_CH2_MASK       // Interrupt channel for MOSI flags
#define SPI_MISO_FLAG_CHANNEL   CHANNEL1        // Which channel has MISO flags
#define SPI_MOSI_FLAG_CHANNEL   CHANNEL2        // Which channel has MOSI flags

// Definitions for the BRAM controller/block
#define BRAM_BASEADDR   XPAR_XBRAM_0_BASEADDR   // Base address

// Definitions for SPI devices
#define SPI_PERIPHERAL_BASEADDR       XPAR_SPI1_BASEADDR    // Peripheral base address
#define SPI_CONTROLLER_BASEADDR       XPAR_SPI0_BASEADDR    // Controller base address

// IMPORTANT DEFS
/*
 * The following constants map to the XPAR parameters created in the
 * xparameters.h file. They are defined here such that a user can easily
 * change all the needed parameters in one place.
 */
#define EMACPS_BASEADDR         XPAR_XEMACPS_0_BASEADDR  // Base address for the MAC controller

#define ZYNQ_EMACPS_0_BASEADDR 0xE000B000   // Emacs 0 base address
#define ZYNQ_EMACPS_1_BASEADDR 0xE000C000   // Emacs 1 base address

/*
* The idea is that at any given moment, the system will have all of its RX buffers
* allocated but will only 
*/
#define RXBD_CNT       12	/* Number of RxBDs to use */
#define TXBD_CNT       12	/* Number of TxBDs to use */

/* This section was given by Xilinx. Not all definitions are used. */

/*
 * SLCR setting
 */
#define SLCR_LOCK_ADDR			(XPS_SYS_CTRL_BASEADDR + 0x4)
#define SLCR_UNLOCK_ADDR		(XPS_SYS_CTRL_BASEADDR + 0x8)
#define SLCR_GEM0_CLK_CTRL_ADDR		(XPS_SYS_CTRL_BASEADDR + 0x140)
#define SLCR_GEM1_CLK_CTRL_ADDR		(XPS_SYS_CTRL_BASEADDR + 0x144)


#define SLCR_LOCK_KEY_VALUE		0x767B
#define SLCR_UNLOCK_KEY_VALUE		0xDF0D
#define SLCR_ADDR_GEM_RST_CTRL		(XPS_SYS_CTRL_BASEADDR + 0x214)

#define CRL_GEM_DIV_MASK	0x003F3F00
#define CRL_GEM_DIV0_SHIFT	8
#define CRL_GEM_DIV1_SHIFT	16

#define CRL_GEM_DIV_VERSAL_MASK		0x0003FF00
#define CRL_GEM_DIV_VERSAL_SHIFT	8

#define JUMBO_FRAME_SIZE	10240

#define GEMVERSION_ZYNQMP	0x7
#define GEMVERSION_VERSAL	0x107
/* End of aforementioned section */

/***************** Macros (Inline Functions) Definitions ********************/


/**************************** Type Definitions ******************************/

/*
 * Define an aligned data type for an ethernet frame. This declaration is
 * specific to the GNU compiler
 */
#ifdef __ICCARM__
typedef char EthernetFrame[XEMACPS_MAX_VLAN_FRAME_SIZE_JUMBO];
#else
typedef char EthernetFrame[XEMACPS_MAX_VLAN_FRAME_SIZE_JUMBO]
__attribute__ ((aligned(64)));
#endif

/************************** Function Prototypes *****************************/

/*
 * Utility functions implemented in xemacps_example_util.c
 */
void EmacPsUtilSetupUart(void);
void EmacPsUtilFrameHdrFormatMAC(u32 FramePtr, char *DestAddr);
void EmacPsUtilFrameHdrFormatType(u32 FramePtr, u16 FrameType);
void EmacPsUtilFrameSetPayloadData(u32 FramePtr, u32 PayloadSize, u8* dataPtr);
void EmacPsUtilFrameMemClear(EthernetFrame *FramePtr);

// START ADDITION
void EmacPsUtilPartialMemClear(EthernetFrame *FramePtr, u32 size);
// END ADDITION

LONG EmacPsUtilConfigurePhy(XEmacPs *XEmacPsInstancePtr, u32 Speed);
void EmacPsUtilstrncpy(char *Destination, const char *Source, u32 n);
void EmacPsUtilErrorTrap(const char *Message);
void EmacpsDelay(u32 delay);

/*
 * GPIO Setup/Initialization Functions
 */
int RunSetup();
int InitGpio(XGpio* gpio_instance, XGpio_Config** gpio_config, u32 baseAddr, u8 isDual,
    u32 channel1_dir, u32 channel2_dir);
int InitGpioInterrupts(XGpio* gpio_instance, XGpio_Config** gpio_config, void* intr_handler, u32 channel);

int InitBram(XBram* bram_instance, u32 baseAddr);
int InitSpiPs(XSpiPs* spi_instance, u32 baseAddr, void* status_handler, u8 isController);

/*
 * GPIO Interrupt Handlers
 */
void Pushbutton_Intr_Handler(void *baseaddr_p);
void Extbutton_Intr_Handler(void *baseaddr_p);
void SpiFlags_Intr_Handler(void *baseaddr_p);

/*
 * Ethernet Configuration/Initialization Drivers
 */
LONG InitGigabitEth(XEmacPs *EmacPsInstancePtr, u32 baseAddr, void* sendHandler,
                    void* recvHandler, void* errorHandler);

LONG InitBdRing(XEmacPs *EmacPsInstancePtr, u32 bd_space_ptr, u32 frame_buf, u32 buf_size,
                u32 numBd, u32 txOrRx);

LONG SetLocalMAC(XEmacPs *EmacPsInstancePtr);
LONG SetDestinationMAC(void);

void XEmacPsClkSetup(XEmacPs *EmacPsInstancePtr);

LONG BdRingAllocEnqueue(XEmacPs *EmacPsInstancePtr, u32 numBd, u8 txOrRx);
LONG BdRingDequeueFree(XEmacPs *EmacPsInstancePtr, u8 realloc, u8 txOrRx);

void TxFrameSetup(XEmacPs *EmacPsInstancePtr, char *destinationMAC, u32 payloadSize, u8* dataPtr);

LONG EmacPsConfigMarvellPhy100(XEmacPs *EmacPsInstancePtr, u32 PhyAddr);

/************************** Variable Definitions ****************************/

extern XEmacPs EmacPsInstance;	/* Device instance used throughout examples */
extern char EmacPsMAC[];	/* Local MAC address */
extern char DestinationMAC[]; // Address to send to

// GPIO peripherals
extern XGpio leds, dipswitches, pushbuttons, extbutton, spiflags;

// SPI peripherals
extern XSpiPs spi_peripheral, spi_controller;

// BRAM peripherals
extern XBram bram;
extern XBram_Config* bram_config;
extern int txdata_offset; // Offset for the current Tx data in BRAM
extern int rxdata_offset; // Offset for the current Rx data in BRAM

extern LONG Status; // Used for tracking the outputs of functions

extern volatile s32 FramesRx; // The Rx frame address
extern volatile s32 FramesTx; // The Tx frame address

extern u8 num_received; // Number of frames received
extern u8 num_sent;     // Number of frames sent

// COMMENT THIS OUT TO DISABLE DEBUGGING PRINT STATEMENTS
#define setup_verbose 1
#define running_verbose 1
#define teardown_verbose 1

#define verbose running_verbose || setup_verbose || teardown_verbose

#define PAYLOAD_SIZE    4 // Bytes
#define TX_FRAME_LENGTH XEMACPS_HDR_SIZE + PAYLOAD_SIZE // Length of a Tx frame

#define RXBD_ADDR_MASK   0xFFFFFFFC // Mask for accessing the frame address parameter of an RxBd

#define BRAM_TX_OFFSET    0x00000 // Data sent by this board will be read from here
#define BRAM_RX_OFFSET   0x01000  // Data received by this board will be written to here

// Status LED masks
#define STATUS_LED_MASK 0x1 // JB2

// SPI signal masks
#define DATA_READY_MASK 0x01 // JB7

#define NUM_TESTS   5 // Number of frames sent during the testing procedure

#define SPI_CLOCK_PRESCALER XSPIPS_CLK_PRESCALE_16 // Should give a 10 MHz clock
#define SPI_CONTROLLER_OPTIONS XSPIPS_MASTER_OPTION | XSPIPS_FORCE_SSELECT_OPTION // Enables controller mode on an SPI peripheral
#define SPI_CS  0x0 // Chip select 0 should be used to access the SPI peripheral

#endif /* DUAL_SPI_ETH.H */
