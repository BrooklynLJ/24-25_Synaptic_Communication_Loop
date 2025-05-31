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
* Date last modified: 5/29/25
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

#include "dual_spi_eth.h"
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
* This function places a pattern in the payload section of a frame based on
* the pre-set PAYLOAD_SIZE and a starting pointer to the data.
*
* @param    FramePtr is a pointer to the frame to change.
* @param    PayloadSize is the number of bytes in the payload that will be set.
*
* @return   None.
*
* @note     Modified by Isaac Towne.
*
*****************************************************************************/
void EmacPsUtilFrameSetPayloadData(u32 FramePtr, u32 PayloadSize, u8* dataPtr)
{
	u32 BytesLeft = PayloadSize;
	u8 *Frame;

	/*
	 * Set the frame pointer to the start of the payload area
	 */
	Frame = ((u8*)(UINTPTR)FramePtr + XEMACPS_HDR_SIZE);

    // Add the data to the frame one byte at a time
    while(BytesLeft) {
        *Frame++ = *dataPtr;
        dataPtr++;
        BytesLeft--;
    }

    // MAYBE REMOVE IN FUTURE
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
* This function configures the PHY to the desired speed and duplex and sets
* default RJ45 connector LED behavior. Enables loopback and/or auto-negotiation
* if desired. Further changes to values should be made using functions found in 
* marvellphy_driver.c and values found in marvellphy.h
*
* Valid inputs for speed: SPEED_1000MBPS, SPEED_100MBPS, SPEED_10MBPS
* Valid inputs for duplex: FULL_DUPLEX, HALF_DUPLEX
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
* @param    speed - The desired communication speed
* @param    duplex - The desired duplex
* @param    enable_loopback - If loopback should be enabled (TRUE or FALSE)
* @param    enable_an - If auto-negotiation should be enabled (TRUE or FALSE)
*
* @return   XST_SUCCESS if successful, else XST_FAILURE.
*
* @note     Modified by Isaac Towne to use marvellphy_driver.c.
*
*****************************************************************************/
LONG ConfigMarvellPhy(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 speed, u32 duplex,
    u32 enable_loopback, u32 enable_an) {
    LONG Status;

    // Configure the speed and duplex
    Status = PhySetSpeedAndDuplex(EmacPsInstancePtr, phyAddr, speed, duplex);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Enable loopback if desired
    Status = (enable_loopback) ? PhyEnableLoopback(EmacPsInstancePtr, phyAddr)
                               : PhyDisableLoopback(EmacPsInstancePtr, phyAddr);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Enable auto-negotiation if desired
    Status = (enable_an) ? PhyEnableAutonegotiation(EmacPsInstancePtr, phyAddr)
                         : PhyDisableAutonegotiation(EmacPsInstancePtr, phyAddr);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Set the default LED behavior based on the desired speed

    // LED[0] config
    Status = PhySetLEDBehavior(EmacPsInstancePtr, phyAddr, LED0, 
        MARVELL_LED0_LINK_SPEED_BLINK_MASK);

    // LED[1] config
    Status |= PhySetLEDBehavior(EmacPsInstancePtr, phyAddr, LED1,
        MARVELL_LED1_RECV_ON_MASK);

    // Perform a software reset to save the modifications
    Status |= PhyPerformSoftwareReset(EmacPsInstancePtr, phyAddr);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // If loopback is disabled, perform auto-negotiation (if applicable) and 
    // establish a link
    if(!enable_loopback) {
        // Debug statements
        #ifdef setup_verbose
            if(enable_an) {
                xil_printf("\r\nPerforming auto-negotiation and establishing link --- ");
            } else {
                xil_printf("\r\nEstablishing link --- ");
            }
        #endif

        Status = PhyNegotiateAndLink(EmacPsInstancePtr, phyAddr);
        if(Status != XST_SUCCESS) {
            return XST_FAILURE;
        }

        // Debug statements
        #ifdef setup_verbose
            xil_printf("SUCCESS\r\n");
        #endif
    }
    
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

* Valid inputs for speed: SPEED_1000MBPS, SPEED_100MBPS, SPEED_10MBPS
* Valid inputs for duplex: FULL_DUPLEX, HALF_DUPLEX
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    speed - The desired communication speed
* @param    duplex - The desired duplex
* @param    enable_loopback - If loopback should be enabled (TRUE or FALSE)
* @param    enable_an - If auto-negotiation should be enabled (TRUE or FALSE)
*
* @return   XST_SUCCESS if successful, else XST_FAILURE.
*
* @note     Modified by Isaac Towne.
*
*****************************************************************************/
LONG EmacPsUtilConfigurePhy(XEmacPs *EmacPsInstancePtr, u32 speed, u32 duplex,
     u32 enable_loopback, u32 enable_an)
{
	LONG Status;
	u32 PhyAddr;

	/*
	 * Detect the PHY address
	 */
	PhyAddr = XEmacPsDetectPHY(EmacPsInstancePtr);

	if (PhyAddr >= 32) {
		EmacPsUtilErrorTrap("Error detect phy");
		return XST_FAILURE;
    }

    // Configure the PHY
    Status = ConfigMarvellPhy(EmacPsInstancePtr, PhyAddr, speed, duplex, enable_loopback,
        enable_an);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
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
