/******************************************************************************
* Copyright (C) 2010 - 2022 Xilinx, Inc.  All rights reserved.
* Copyright (C) 2022 - 2023 Advanced Micro Devices, Inc. All rights reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/

/****************************************************************************/
/**
*
* @file xemacps_example_util.c
*
* This file implements the utility functions for the XEmacPs example code.
*
* @note Modified by Isaac Towne, Rose-Hulman Institute of Technology, where indicated.
* Date last modified: 5/30/25
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who  Date     Changes
* ----- ---- -------- -------------------------------------------------------
* 1.00a wsy  01/10/10 First release
* 1.00a asa  01/24/12 A new version of EmacPsUtilEnterLoopback is used for
* 		      Zynq boards. Now there are two versions of
* 		      EmacPsUtilEnterLoopback, one for PEEP and one for Zynq.
* 		      If the example is to be run  on a PEEP board, define PEEP
* 		      in xemacps_example.h.
* 1.01a asa  02/27/12 The sleep value after PHY loopback is setup is reduced
*		      for Zynq.
* 3.0   kpc  01/23/15 Removed PEEP board related code
* 3.2	hk   09/30/15 Added support for TI PHY DP83867
* 3.2   mus  02/20/16 Added support for microblaze.
* 3.9   hk   02/12/19 Use selected speed in loopback mode.
* 3.14  sk   12/23/20 Correct variable name to delay in EmacpsDelay() function
* 		      to fix the doxygen warning.
* </pre>
*
*****************************************************************************/

/***************************** Include Files ********************************/

#include "dual_eth.h"
#include "sleep.h"
#include <xemacps.h>
#include <xil_types.h>

/************************** Variable Definitions ****************************/

XEmacPs EmacPsInstance;	/* XEmacPs instance used throughout examples */

/****************************************************************************/
/**
*
* Set the MAC addresses in the frame.
*
* @param    FramePtr is the pointer to the frame.
* @param    DestAddr is the Destination MAC address.
*
* @return   None.
*
* @note     None.
*
*****************************************************************************/
void EmacPsUtilFrameHdrFormatMAC(u32 FramePtr, char *DestAddr)
{
	char *Frame = (char *)(UINTPTR)FramePtr;
	char *SourceAddress = EmacPsMAC;
	u32 Index;

	/* Destination address */
	for (Index = 0; Index < XEMACPS_MAC_ADDR_SIZE; Index++) {
		*Frame++ = *DestAddr++;
	}

	/* Source address */
	for (Index = 0; Index < XEMACPS_MAC_ADDR_SIZE; Index++) {
		*Frame++ = *SourceAddress++;
	}
}

/****************************************************************************/
/**
*
* Set the frame type for the specified frame.
*
* @param    FramePtr is the pointer to the frame.
* @param    FrameType is the Type to set in frame.
*
* @return   None.
*
* @note     None.
*
*****************************************************************************/
void EmacPsUtilFrameHdrFormatType(u32 FramePtr, u16 FrameType)
{
	char *Frame = (char *)(UINTPTR)FramePtr;

	/*
	 * Increment to type field
	 */
	Frame = Frame + 12;
	/*
	 * Do endian swap from little to big-endian.
	 */
	FrameType = Xil_EndianSwap16(FrameType);
	/*
	 * Set the type
	 */
	*(u16 *) Frame = FrameType;
}

/****************************************************************************/
/**
* This function places a pattern in the payload section of a frame by reading from
* the tx_data section of BRAM.
*
* @param    FramePtr is a pointer to the frame to change.
*
* @return   None.
*
* @note     Modified by Isaac Towne.
*
*****************************************************************************/
void EmacPsUtilFrameSetPayloadData(u32 FramePtr)
{
	u32 *Frame;

	/*
	 * Set the frame pointer to the start of the payload area
	 */
	Frame = (u32 *)((u8*)(UINTPTR)FramePtr + XEMACPS_HDR_SIZE);

    // Turn on the Tx LED
    XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, XGpio_DiscreteRead(&extbutton, EXTBUTTON_OUTPUT_CHANNEL) | TX_LED_MASK);
    
	// Read the data from BRAM
    u32 data = Xil_In32(bram_config->BaseAddress + BRAM_TX_OFFSET + txdata_offset*sizeof(u32));
    
	// Add the data to the frame
    *Frame = data;

	// Increment the offset
    txdata_offset++;
}

/****************************************************************************/
/**
* This function sets all bytes of a frame to 0.
*
* @param    FramePtr is a pointer to the frame itself.
*
* @return   None.
*
* @note     None.
*
*****************************************************************************/
void EmacPsUtilFrameMemClear(EthernetFrame *FramePtr)
{
	u32 *Data32Ptr = (u32 *) FramePtr;
	u32 WordsLeft = sizeof(EthernetFrame) / sizeof(u32);

	/* frame should be an integral number of words */
	while (WordsLeft--) {
		*Data32Ptr++ = 0xDEADBEEF;
	}
}

/****************************************************************************/
/**
* This function sets a segment of a bytes in a frame to 0, starting at address
* (char*)(framePtr) + frameOffset and then clearing an area of size bytes.
*
* @param    FramePtr is a pointer to where within an EthernetFrame where memory will
*           be cleared starting at.
* @param    size is the number of bytes to clear (should be an integral number of words)
*
* @return   None.
*
* @note     Written by Isaac Towne.
*
*****************************************************************************/
void EmacPsUtilPartialMemClear(EthernetFrame *FramePtr, u32 size) {

    u32 *dataPtr = (u32 *) FramePtr;
    u32 wordsLeft = size / sizeof(u32);

    while(wordsLeft--) {// Go until no words are left to be cleared == 0
        *dataPtr++ = 0xDEADBEEF;
    }
}


/****************************************************************************/
/**
*
* This function copies data from source to desitnation for n bytes.
*
* @param    Destination is the targeted string to copy to.
* @param    Source is the source string to copy from.
* @param    n is number of bytes to be copied.
*
* @note     This function is similar to strncpy(), however strncpy will
*           stop either at null byte or n bytes is been copied.
*           This function will copy n bytes without checking the content.
*
*****************************************************************************/
void EmacPsUtilstrncpy(char *Destination, const char *Source, u32 n)
{
	do {
		*Destination++ = *Source++;
	}
	while (--n != 0);
}


/****************************************************************************/
/**
*
* This function sets the emacps to loopback mode.
*
* @param    EmacPsInstancePtr is the XEmacPs driver instance.
*
* @note     None.
*
*****************************************************************************/
void EmacPsUtilEnterLocalLoopback(XEmacPs *EmacPsInstancePtr)
{
	u32 reg;

	reg = XEmacPs_ReadReg(EmacPsInstancePtr->Config.BaseAddress,
			      XEMACPS_NWCTRL_OFFSET);
	XEmacPs_WriteReg(EmacPsInstancePtr->Config.BaseAddress,
			 XEMACPS_NWCTRL_OFFSET,
			 reg | XEMACPS_NWCTRL_LOOPEN_MASK);
}


/****************************************************************************/
/**
*
* This function detects the PHY address by looking for successful MII status
* register contents.
*
* @param    The XEMACPS driver instance
*
* @return   The address of the PHY (defaults to 32 if none detected)
*
* @note     None.
*
*****************************************************************************/
#define PHY_DETECT_REG1 2
#define PHY_DETECT_REG2 3

#define PHY_ID_MARVELL	0x141
#define PHY_ID_TI		0x2000

u32 XEmacPsDetectPHY(XEmacPs *EmacPsInstancePtr)
{
	u32 PhyAddr;
	u32 Status;
	u16 PhyReg1;
	u16 PhyReg2;

	for (PhyAddr = 0; PhyAddr <= 31; PhyAddr++) {
		Status = XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr,
					 PHY_DETECT_REG1, &PhyReg1);

		Status |= XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr,
					  PHY_DETECT_REG2, &PhyReg2);

		if ((Status == XST_SUCCESS) &&
		    (PhyReg1 > 0x0000) && (PhyReg1 < 0xffff) &&
		    (PhyReg2 > 0x0000) && (PhyReg2 < 0xffff)) {
			/* Found a valid PHY address */
			return PhyAddr;
		}
	}

	return PhyAddr;		/* default to 32(max of iteration) */
}

/****************************************************************************/
/**
*
* This function configures the PHY to 100 Mbps, full duplex Ethernet and sets
* default RJ45 connector LED behavior. Enables auto-negotiation as well.

*
* @param    The XEMACPS driver instance
* @param    PhyAddr is the address of the PHY
*
* @return   XST_SUCCESS if successful, else XST_FAILURE.
*
* @note     Modified by Isaac Towne.
*
*****************************************************************************/
#define PHY_REG0_RESET    0x8000
#define PHY_REG0_LOOPBACK 0x4000
#define PHY_REG0_10       0x0100
#define PHY_REG0_100      0x2100
#define PHY_REG0_1000     0x0140
#define PHY_REG21_10      0x0030
#define PHY_REG21_100     0x2030
#define PHY_REG21_1000    0x0070
#define PHY_LOOPCR		0xFE
#define PHY_REGCR		0x0D
#define PHY_ADDAR		0x0E
#define PHY_RGMIIDCTL	0x86
#define PHY_RGMIICTL	0x32

#define PHY_REGCR_ADDR	0x001F
#define PHY_REGCR_DATA	0x401F

/* RGMII RX and TX tuning values */
#define PHY_TI_RGMII_ZCU102	0xA8
#define PHY_TI_RGMII_VERSALEMU	0xAB

// START ADDITIONS (Bina Bhatt)
// Bit mask for the autonegotiation complete bit in register 1 of the PHY
#define PHY_R1_AN_COMPLETE  0x0020
// Bit mask for the "link is up" bit in register 1 of the PHY
#define PHY_R1_LINK_UP      0x0004
// END ADDITIONS

LONG EmacPsConfigMarvellPhy100(XEmacPs *EmacPsInstancePtr, u32 PhyAddr) {
    LONG Status;
    u16 data;

    // Configure the speed to 100 Mbps and set full duplex
    data = 0x3100;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 0, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CONFIGURE SPEED AND DUPLEX\r\n");
        return XST_FAILURE;
    }

    // Configure to advertise 100Base-TX Full-Duplex during auto-negotiation
    data = 0x0101;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 4, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CONFIGURE AUTO-NEGOTIATION ADVERTISEMENT\r\n");
        return XST_FAILURE;
    }

    // Configure to not advertise 1000Base-T during auto-negotiation
    data = 0x0000;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 9, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO DISABLE 1000Base-T ADVERTISEMENT\r\n");
        return XST_FAILURE;
    }

    // Change page to page 2
    data = 0x0002;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 22, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CHANGE PAGE FROM 0 TO 2\r\n");
        return XST_FAILURE;
    }

    // Configure MAC loopback speed and timing control
    data = 0x2230;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 21, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CONFIGURE MAC CONTROL REGISTER\r\n");
        return XST_FAILURE;
    }

    // Change page to page 3
    data = 0x0003;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 22, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CHANGE PAGE FROM 2 TO 3\r\n");
        return XST_FAILURE;
    }

    // Configure RJ45 connector LED behavior
    data = 0x1002;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 16, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CONFIGURE LED BEHAVIOR\r\n");
        return XST_FAILURE;
    }

    // Change page to page 0
    data = 0x0000;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 22, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO CHANGE PAGE FROM 3 TO 2\r\n");
        return XST_FAILURE;
    }

    // Perform a software reset to save the modifications
    // Read the current register values
    Status = XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr, 0, &data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO READ FROM PAGE 0 REGISTER 0\r\n");
        return XST_FAILURE;
    }

    // Perform the software reset
    data |= 0x8000;
    Status = XEmacPs_PhyWrite(EmacPsInstancePtr, PhyAddr, 0, data);
    if(Status != XST_SUCCESS) {
        xil_printf("FAILED TO PERFORM SOFTWARE RESET\r\n");
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("\r\nPerforming autonegotiation --- ");
    #endif

    // Wait for auto-negotiation to complete
    data = 0x0000;
    XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr, 1, &data);
    while (!(data & 0x0020)) {
        sleep(1);
        XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr, 1, &data);
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Establishing link --- ");
    #endif

    // Wait for the link to be established
    data = 0x0000;
    XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr, 17, &data);
    while(!(data & 0x0400)) {
        sleep(1);
        XEmacPs_PhyRead(EmacPsInstancePtr, PhyAddr, 17, &data);
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
    #endif

    // Slight delay
	EmacpsDelay(1);

	return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* This function provides delays in seconds
*
* @param    delay in seconds
*
* @return   None.
*
* @note     for microblaze the delay is not accurate and it need to tuned.
*
*****************************************************************************/
void EmacpsDelay(u32 delay)
{
	sleep(delay);
}

/****************************************************************************/
/**
*
* This function handles identifying the PHY and configuring it.
* Currently only can configure 100 Mbps Ethernet.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    speed - The desired communication speed
*
* @return   XST_SUCCESS if successful, else XST_FAILURE.
*
* @note     Modified by Isaac Towne.
*
*****************************************************************************/
LONG EmacPsUtilConfigurePhy(XEmacPs *EmacPsInstancePtr, u32 Speed)
{
	LONG Status;
	// u16 PhyIdentity;
	u32 PhyAddr;

	/*
	 * Detect the PHY address
	 */
	PhyAddr = XEmacPsDetectPHY(EmacPsInstancePtr);

	if (PhyAddr >= 32) {
		EmacPsUtilErrorTrap("Error detect phy");
		return XST_FAILURE;
    }

    if(Speed == 100) {
        Status = EmacPsConfigMarvellPhy100(EmacPsInstancePtr, PhyAddr);	
        if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap("Error setup phy loopback");
		return XST_FAILURE;
        }
    }
	
	return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* This function is called by example code when an error is detected. It
* can be set as a breakpoint with a debugger or it can be used to print out
* the given message if there is a UART or STDIO device.
*
* @param    Message is the text explaining the error
*
* @return   None
*
* @note     None
*
*****************************************************************************/
void EmacPsUtilErrorTrap(const char *Message)
{
	static u32 Count = 0;

	Count++;

#ifdef STDOUT_BASEADDRESS
	xil_printf("%s\r\n", Message);
#else
	(void) Message;
#endif
}
