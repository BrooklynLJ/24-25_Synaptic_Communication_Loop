/****************************************************************************/
/**
*
* @author Isaac Towne, Rose-Hulman Institute of Technology
*
* @file marvellphy_driver.c
*
* Date created: 5-22-25
* Date last modified: 5-28-25
*
* This file contains basic functions for configuing the Marvell 88E1518 PHY, 
* which is only capable of copper communication and is used by the ZedBoard to
* facilitate Ethernet communication.
*
*****************************************************************************/

/***************************** Include Files ********************************/

#include "dual_spi_eth.h"

/**************************** Global Variables ******************************/

// Keeps track of the current page to prevent unnecessary page changes
u32 current_page = -1;

/****************************************************************************/
/**
* Triggers a software reset for the Marvell 88E1518 PHY, which
* allows some changes in pages 0, 2, 3, 5, and 7 to take effect.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhyPerformSoftwareReset(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Trigger the software reset
    return Status | XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG, 
        reg_data | MARVELL_SOFTWARE_RESET_MASK);
}

/****************************************************************************/
/**
* Starts auto-negotiation (if enabled) and establishes a link needed for 
* successful Ethernet communication.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
* @note     A software reset is required for changes to take effect.
*
****************************************************************************/
int PhyNegotiateAndLink(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // See if auto-negotiation is enabled, and start auto-negotiation if so
    if(reg_data & MARVELL_ENABLE_AN_MASK) {
        Status = PhyRestartAutonegotiation(EmacPsInstancePtr, phyAddr);
        if(Status != XST_SUCCESS) {
            return XST_FAILURE;
        }

        // Wait for auto-negotiation to finish
        do {
            sleep(1); // Slight delay

            // Get the auto-negotiation status (page 0, register 1)
            Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
                MARVELL_CSR_REG, &reg_data);
            if(Status != XST_SUCCESS) {
                return XST_FAILURE;
            }
            
        } while(!(reg_data & MARVELL_AN_COMPLETE_MASK));
    }

    // Wait for a link to be established
    do {
        sleep(1); // Slight delay

        // Get the link status (page 0, register 17)
        Status = PhyGetLinkStatus(EmacPsInstancePtr, phyAddr);
        if(Status == XST_FAILURE) {
            return XST_FAILURE;
        }
    } while(Status != LINK_UP);
    
    return XST_SUCCESS;
}

/****************************************************************************/
/**
* Sets the behavior of an LED on the RJ45 connector on the Xilinx ZedBoard.
* LED[0] is the left LED of the connector and LED[1] is the right LED of the
* connector. Options can be seen in marvellphy.h.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
* @param    led_num - Which LED is being modified (LED0 or LED1)
* @param    setting - The mask for the desired LED setting
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhySetLEDBehavior(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 led_num, u32 setting) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the LFCR (page 3, register 16)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_3,
        MARVELL_LFCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    
    // Clear the current setting
    reg_data &= (led_num == LED0) ? ~(MARVELL_LED0_MASK) : ~(MARVELL_LED1_MASK);

    // Set the new behavior
    return XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_LFCR_REG,
        reg_data | setting);
}

/****************************************************************************/
/**
* Sets the Ethernet communication speed and duplex. This should match the value 
* set when configuring the Ethernet clock for the processor in Vivado. This 
* function will also update the loopback speed and advertisement settings to 
* ensure the desired speed will be advertised during auto-negotiation.
*
* Valid inputs for speed: SPEED_1000MBPS, SPEED_100MBPS, SPEED_10MBPS
* Valid inputs for duplex: FULL_DUPLEX, HALF_DUPLEX
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
* @param    speed - The desired Ethernet communication speed
* @param    duplex - The desired duplex
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE 
*
* @note     A software reset is required for changes to take effect.
*
****************************************************************************/
int PhySetSpeedAndDuplex(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 speed, u32 duplex) {
    u32 Status;
    u16 reg_data;

    // Get the masks for the desired speed and duplex
    u32 speed_mask = (speed == SPEED_1000MBPS) ? (MARVELL_1000MBPS_MASK) 
                    : (speed == SPEED_100MBPS) ? (MARVELL_100MBPS_MASK) 
                    : (MARVELL_10MBPS_MASK);

    u32 loopback_speed_mask = (speed == SPEED_1000MBPS) ? (MARVELL_1000MBPS_LOOPBACK_MASK) 
                             : (speed == SPEED_100MBPS) ? (MARVELL_100MBPS_LOOPBACK_MASK) 
                             : (MARVELL_10MBPS_LOOPBACK_MASK);

    u32 duplex_mask = (duplex == FULL_DUPLEX) ? (MARVELL_FULL_DUPLEX_MASK)
                                              : (MARVELL_HALF_DUPLEX_MASK);

    /* CONFIGURE THE COMMUNICATION SPEED AND DUPLEX */

    // Read the current contents of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Set the communication speed and duplex
    Status |= XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG, 
            reg_data | speed_mask || duplex_mask);

    /* CONFIGURE THE 100MBPS AND 10MBPS ADVERTISEMENT SETTINGS */

    // Read the current contents of the CAAR (page 0, register 4)
    Status = XEmacPs_PhyRead(EmacPsInstancePtr, phyAddr, MARVELL_CAAR_REG, &reg_data);

    // Clear the current advertisement settings
    reg_data &= !(MARVELL_ALL_ADVERTISE_MASK);

    // Set the appropriate advertisement values
    if(speed == SPEED_100MBPS) {
        reg_data |= (duplex == FULL_DUPLEX) ? MARVELL_ADVERTISE_100BASETX_FD_MASK
                                            : MARVELL_ADVERTISE_100BASETX_HD_MASK;
    } else if(speed == SPEED_10MBPS) {
        reg_data |= (duplex == FULL_DUPLEX) ? MARVELL_ADVERTISE_10BASETX_FD_MASK
                                            : MARVELL_ADVERTISE_10BASETX_HD_MASK;
    }

    // Write the changes to the register
    Status |= XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CAAR_REG, reg_data);    

    /* CONFIGURE THE 1000MBPS ADVERTISEMENT SETTINGS */

    // Read the current contents of the GCR (page 0, register 9)
    Status |= XEmacPs_PhyRead(EmacPsInstancePtr, phyAddr, MARVELL_GCR_REG, &reg_data);

    // Clear the current advertisement settings
    reg_data &= !(MARVELL_ALL_GIGABIT_ADVERTISE_MASK);

    // Set the appropriate advertisement values
    if(speed == SPEED_1000MBPS) {
        reg_data |= (duplex == FULL_DUPLEX) ? MARVELL_ADVERTISE_1000BASET_FD_MASK
                                            : MARVELL_ADVERTISE_1000BASET_HD_MASK;
    }

    // Write the changes to the register
    Status |= XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_GCR_REG, reg_data);

    /* CONFIGURE THE LOOPBACK SPEED SETTINGS */

    // Read the current contents of the MSCR2 (page 2, register 21)
    Status |= PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_2,
        MARVELL_MSCR2_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    
    // Clear the current loopback speed settings
    reg_data &= !(MARVELL_ALL_LOOPBACK_SPEEDS_MASK);

    // Set the loopback speed
    Status |= XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_MSCR2_REG,
            reg_data | loopback_speed_mask);
        
    // Everything has been set, so return Status
    return Status;
}

/****************************************************************************/
/**
* Changes the current register page of the Marvell 88E1518 PHY to a desired page.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
* @param    dest_page - The destination page
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhyChangePage(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 dest_page) {

    return XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CHANGE_PAGE_REG, dest_page);
}

/****************************************************************************/
/**
* Reads the data from a specific register of the Marvell 88E1518 PHY.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
* @param    page - The page of the desired register
* @param    reg - The register to be read from
* @param    data_ptr - A pointer to where the register data should be stored
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhyGetRegData(XEmacPs *EmacPsInstancePtr, u32 phyAddr, u32 page, u32 reg, u16 *data_ptr) {
    u32 Status;

    // Change to the desired page
    if(current_page != page) {
        Status = PhyChangePage(EmacPsInstancePtr, phyAddr, page);
        if(Status != XST_SUCCESS) {
            return XST_FAILURE;
        }

        // Update current_page
        current_page = page;
    }

    // Read the data
    return XEmacPs_PhyRead(EmacPsInstancePtr, phyAddr, reg, data_ptr);
}

/****************************************************************************/
/**
* Enables auto-negotiation for the Marvell 88E1518 PHY.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
* @note     A software reset is required for changes to take effect.
*
****************************************************************************/
int PhyEnableAutonegotiation(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Enable auto-negotiation
    return Status | XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG,
        reg_data | MARVELL_ENABLE_AN_MASK);
}

/****************************************************************************/
/**
* Disables auto-negotiation for the Marvell 88E1518 PHY.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs Instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
* @note     A software reset is required for changes to take effect.
*
****************************************************************************/
int PhyDisableAutonegotiation(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Disable auto-negotiation
    return Status | XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG,
        reg_data & ~MARVELL_ENABLE_AN_MASK);
}

/****************************************************************************/
/**
* Restarts the auto-negotiation process for the Marvell 88E1518 PHY.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhyRestartAutonegotiation(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Restart auto-negotiation
    return Status | XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG,
        reg_data | MARVELL_RESTART_AN_MASK);
}

/****************************************************************************/
/**
* Enables loopback on the Marvell 88E1518 PHY. This will break any established links.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhyEnableLoopback(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Enable loopback
    return Status | XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG,
        reg_data | MARVELL_LOOPBACK_ENABLE_MASK);
}

/****************************************************************************/
/**
* Disables loopback on the Marvell 88E1518 PHY.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   XST_SUCCESS to indicate success, otherwise XST_FAILURE
*
****************************************************************************/
int PhyDisableLoopback(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CCR (page 0, register 0)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CCR_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Enable loopback
    return Status | XEmacPs_PhyWrite(EmacPsInstancePtr, phyAddr, MARVELL_CCR_REG,
        reg_data & ~MARVELL_LOOPBACK_ENABLE_MASK);
}

/****************************************************************************/
/**
* Returns the speed set through auto-negotiation for the Marvell 88E1518 PHY. This
* data is only valid once auto-negotiation has completed.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   SPEED_1000MBPS, SPEED_100MBPS, SPEED_10MBPS, or XST_FAILURE on failure
            or if auto-negotiation has not be completed
*
****************************************************************************/
int PhyGetNegotiatedSpeed(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CSSR1 (page 0, register 17)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CSSR1_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Return if the speed and duplex have not been resolved
    if(!(reg_data & MARVELL_SPEED_DUPLEX_RESOLVED_MASK)) {
        return XST_FAILURE;
    }
    
    // Determine the resolved speed
    reg_data &= MARVELL_SPEED_STATUS_MASK; // Get the speed bits
    return (reg_data == MARVELL_RESOLVED_1000MBPS_MASK) ? SPEED_1000MBPS
            : (reg_data == MARVELL_RESOLVED_100MBPS_MASK) ? SPEED_100MBPS
            : (reg_data == MARVELL_RESOLVED_10MBPS_MASK) ? SPEED_10MBPS
            : (XST_FAILURE);
}

/****************************************************************************/
/**
* Returns the live status of the link for the Marvell 88E1518 PHY.
*
* @param    EmacPsInstancePtr - The pointer to the XEmacPs instance
* @param    phyAddr - The address of the PHY
*
* @return   LINK_UP, LINK_DOWN, or XST_FAILURE on failure
*
****************************************************************************/
int PhyGetLinkStatus(XEmacPs *EmacPsInstancePtr, u32 phyAddr) {
    u32 Status;
    u16 reg_data;

    // Read the current data of the CSSR1 (page 0, register 17)
    Status = PhyGetRegData(EmacPsInstancePtr, phyAddr, MARVELL_PAGE_0,
        MARVELL_CSSR1_REG, &reg_data);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Determine if the link is up
    return (reg_data & MARVELL_COPPER_LINK_UP_RT_MASK) ? LINK_UP   
                                                       : LINK_DOWN;
}
