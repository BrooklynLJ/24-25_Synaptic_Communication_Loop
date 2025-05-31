/******************************************************************************
* Author: Isaac Towne
* Date Last Modified: 5/29/25
******************************************************************************/

/****************************************************************************/
/**
*
* @file eth_driver.c
*
* Implements functions for Ethernet module configuration for a Xilinx ZedBoard.
* Also implements driver functions to aid with DMA interfacing and data processing
* for use in dual_eth_spi_tester.c. 
*
*****************************************************************************/

/***************************** Include Files ********************************/
#include "dual_spi_eth.h"

#ifdef verbose
    #include <stdio.h>
#endif

// Local MAC address template
char EmacPsMAC[] = {0x00, 0x0a, 0x35, 0x01, 0x02, 0x00};

// Destination MAC address template
char DestinationMAC[] = {0x00, 0x0a, 0x35, 0x01, 0x02, 0x00};

// For debugging purposes
#ifdef verbose
    char buf[64];
#endif

/****************************************************************************/
/**
*
* Initializes and enables the interrupts for an XEmacPs object (a processing
* system Ethernet module).
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance to configure
* @param    baseAddr - Base address of the XEmacPs instance (found in xparameters.h)
* @param    sendHandler - Pointer to the status handler for Tx interrupts
* @param    recvHandler - Pointer to the status handler for Rx interrupts
* @param    errorHandler - Pointer to the status handler for Rx and Tx errors
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		The send, receive, and error handlers are NOT interrupt handlers, but
*           are called by the interrupt handler implemented in the XEmacPs driver
*           upon various interrupts being thrown.
*
****************************************************************************/
LONG InitGigabitEth(XEmacPs *EmacPsInstancePtr, u32 baseAddr, void* sendHandler,
                    void* recvHandler, void* errorHandler) {
    // Initialize local variables
    LONG Status;
    XEmacPs_Config *eth_config;

    // Look up the configuration
    eth_config = XEmacPs_LookupConfig(baseAddr);

    // Debug statements
    #ifdef setup_verbose
        xil_printf("\r\nInitializing Ethernet --- ");
    #endif

    // Initialize the device
    Status = XEmacPs_CfgInitialize(EmacPsInstancePtr, eth_config, eth_config->BaseAddress);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Setting up interrupt callbacks:\r\n");
        xil_printf("\t- Send Handler --- ");
    #endif

    // Set the send handler
    Status = XEmacPs_SetHandler(EmacPsInstancePtr, XEMACPS_HANDLER_DMASEND,
                                sendHandler, EmacPsInstancePtr);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("\t- Receive Handler --- ");
    #endif

    // Set the receive handler
    Status = XEmacPs_SetHandler(EmacPsInstancePtr, XEMACPS_HANDLER_DMARECV,
                               recvHandler, EmacPsInstancePtr);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("\t- Error Handler --- ");
    #endif

    // Set the error handler
    Status = XEmacPs_SetHandler(EmacPsInstancePtr, XEMACPS_HANDLER_ERROR,
                                errorHandler, EmacPsInstancePtr);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
    #endif
    
    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* Initializes and enables the interrupts for an XEmacPs object (a processing
* system Ethernet module).
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance to configure
* @param    baseAddr - Base address of the XEmacPs instance (found in xparameters.h)
* @param    sendHandler - Pointer to the status handler for Tx interrupts
* @param    recvHandler - Pointer to the status handler for Rx interrupts
* @param    errorHandler - Pointer to the status handler for Rx and Tx errors
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		The send, receive, and error handlers are NOT interrupt handlers, but
*           are called by the interrupt handler implemented in the XEmacPs driver
*           upon various interrupts being thrown.
*
****************************************************************************/
LONG InitBdRing(XEmacPs *EmacPsInstancePtr, u32 bd_space_ptr, u32 frame_buf, u32 buf_size,
                u32 numBd, u32 txOrRx) {
    // Initialize local variables
    LONG Status;
    XEmacPs_Bd template;

    XEmacPs_BdRing* bdRing = (txOrRx == XEMACPS_RECV) ? &XEmacPs_GetRxRing(EmacPsInstancePtr) 
                                                      : &XEmacPs_GetTxRing(EmacPsInstancePtr);

    // Debug statements
    #ifdef setup_verbose
        if(txOrRx == XEMACPS_RECV) {
            xil_printf("\r\nCreating RxBd space --- ");
        } else {
            xil_printf("\r\nCreating TxBd space --- ");
        }
    #endif

    // Create the ring (no memory management unit is used, so the virtual
    // and physical addresses for the ring are the same)
    Status = XEmacPs_BdRingCreate(bdRing, (UINTPTR)bd_space_ptr, (UINTPTR)bd_space_ptr,
                                  XEMACPS_BD_ALIGNMENT, numBd);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
        
        if(txOrRx == XEMACPS_RECV)
            xil_printf("Cloning RxBd space --- ");
        else
            xil_printf("Cloning TxBd space --- ");
    #endif

    // Create the template for the individual bds in the ring   
    XEmacPs_BdClear(&template); // Clear the template

    // Set the used bit for template if creating the TxBd ring
    if(txOrRx == XEMACPS_SEND) {
        XEmacPs_BdSetStatus(&template, XEMACPS_TXBUF_USED_MASK);
    }

    // Clone the template into the bd ring
    Status = XEmacPs_BdRingClone(bdRing, &template, txOrRx);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        if(txOrRx == XEMACPS_RECV) {
            xil_printf("Configuring RxBd address word --- ");
        } else {
            xil_printf("Configuring TxBd address word --- ");
        }
    #endif

    // Partition the frame_buf into numBd equal, word aligned chunks
    u32 chunk_size = buf_size / numBd; // Determine the size of each chunk
    chunk_size -= chunk_size % XEMACPS_BD_ALIGNMENT; // Make each chunk is word aligned

    // Put in the address the data for each frame should be read
    // from or saved to (for Tx and Rx frames, respectively)
    for(u32 bd_index = 0; bd_index < numBd; bd_index++) {
        XEmacPs_BdSetAddressRx(bdRing->FreeHead + bd_index, 
                        (UINTPTR)((char*)(UINTPTR)frame_buf + bd_index * chunk_size));        
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        if(txOrRx == XEMACPS_RECV) {
            xil_printf("Setting RxBd queue pointer --- ");
        } else {
            xil_printf("Configuring TxBd queue pointer --- ");
        }
    #endif

    // Set the respective DMA queue pointer
    XEmacPs_SetQueuePtr(EmacPsInstancePtr, bdRing->BaseBdAddr, 0, txOrRx);

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
    #endif
    
    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* Uses dipswitches 0-3 of the ZedBoard to code the last nibble of the local MAC
* address and then sets it.
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance to configure
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
****************************************************************************/
LONG SetLocalMAC(XEmacPs *EmacPsInstancePtr) {
    // Use dipswitches 0-3 to configure the last nibble of the local MAC
    EmacPsMAC[5] = (EmacPsMAC[5] & 0xF0) | (XGpio_DiscreteRead(&dipswitches, CHANNEL1) & 0x0F);

    // Debug statements
    #ifdef setup_verbose
        sprintf(buf, "\r\nLocal MAC Address = 0x%02X %02X %02X %02X %02X %02X\r\n",
                EmacPsMAC[0], EmacPsMAC[1], EmacPsMAC[2], EmacPsMAC[3], EmacPsMAC[4], EmacPsMAC[5]);
        xil_printf("%s", buf);
        xil_printf("Setting Local MAC Address --- ");
    #endif

    // Set the local MAC address
    Status = XEmacPs_SetMacAddress(EmacPsInstancePtr, EmacPsMAC, 1);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
    #endif

    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* Uses dipswitches 4-7 of the ZedBoard to code the last nibble of the destination
* MAC address and then sets it.
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance to configure
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
****************************************************************************/
LONG SetDestinationMAC(XEmacPs *EmacPsInstancePtr) {
    // Use dipswitches 4-7 to configure the last nibble of the destination MAC
    DestinationMAC[5] = (DestinationMAC[5] & 0xF0) | ((XGpio_DiscreteRead(&dipswitches, CHANNEL1) & 0xF0) >> 4);

    // Debug statements
    #ifdef setup_verbose
        sprintf(buf, "\r\nDestination MAC Address = 0x%02X %02X %02X %02X %02X %02X\r\n",
                DestinationMAC[0], DestinationMAC[1], DestinationMAC[2], DestinationMAC[3], DestinationMAC[4], DestinationMAC[5]);
        xil_printf("%s", buf);
        xil_printf("Setting Destination MAC Address --- ");
    #endif

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
    #endif

    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* Set up the TxFrame for transmission.
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance
* @param    destinationMAC - The MAC address to send to
* @param    payloadSize - The size of the data being sent
* @param    dataPtr - The pointer to the data to send
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
****************************************************************************/
void TxFrameSetup(XEmacPs *EmacPsInstancePtr, char *destinationMAC, u32 payloadSize, u8* dataPtr) {
    // Initialize local variables
    UINTPTR framePtr = (UINTPTR)(u32)(XEmacPs_BdGetBufAddr((&XEmacPs_GetTxRing(EmacPsInstancePtr))->HwHead));    

    // Debug statements
    #ifdef running_verbose
        xil_printf("\r\nSetting up Tx frame --- ");
    #endif

    // Format the frame
    EmacPsUtilFrameHdrFormatMAC(framePtr, destinationMAC);
    EmacPsUtilFrameHdrFormatType(framePtr, payloadSize);
    EmacPsUtilFrameSetPayloadData(framePtr, payloadSize, dataPtr);
    
    // Flush the TxFrame from the cache if it is not coherent
    if(EmacPsInstancePtr->Config.IsCacheCoherent == 0) {
        // Get the address from the first TxBd, as that will be the start of the EthernetFrame object
        Xil_DCacheFlushRange((UINTPTR)(u32)(XEmacPs_BdGetBufAddr((&XEmacPs_GetTxRing(EmacPsInstancePtr))->BaseBdAddr)),
                             sizeof(EthernetFrame));
    }

    // Debug statements
    #ifdef running_verbose
        xil_printf("SUCCESS\r\n");
    #endif
}

/****************************************************************************/
/**
*
* Allocate and enqueue buffer descriptors to facilitate transmitting and/or
* receiving data.
*
* Valid txOrRx values: XEMACPS_RECV or XEMACPS_SEND
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance to configure
* @param    numBd - The number of Bds to allocate and enqueue
* @param    txOrRx - If TxBds or RxBds are being allocated and enqueued
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note     Any allocated Bds must then be enqueued IN THE SAME ORDER or the DMA will get MAD
*
****************************************************************************/
LONG BdRingAllocEnqueue(XEmacPs *EmacPsInstancePtr, u32 numBd, u8 txOrRx) {
    // Initialize local variables
    LONG Status;
    XEmacPs_Bd *bdSetPtr;
    XEmacPs_BdRing *bdRing = (txOrRx == XEMACPS_RECV) ? &XEmacPs_GetRxRing(EmacPsInstancePtr)
                                                      : &XEmacPs_GetTxRing(EmacPsInstancePtr);

    // Debug statements
    #ifdef running_verbose
        if(txOrRx == XEMACPS_RECV) {
            xil_printf("\r\nAllocating %u RxBds --- ", numBd);
        } else {
            xil_printf("\r\nAllocating %u TxBds --- ", numBd);
        }
    #endif

    // Allocate numBd Bds
    Status = XEmacPs_BdRingAlloc(bdRing, numBd, &bdSetPtr);
    if(Status != XST_SUCCESS) {
        #ifdef running_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Set the necessary bits in the TxBd for transmission (numBd = 1 in this case)
    if(txOrRx == XEMACPS_SEND) {
        #ifdef running_verbose       
            xil_printf("SUCCESS\r\n");

            xil_printf("Preparing TxBd for transmission --- ");
        #endif

        XEmacPs_BdSetLength(bdSetPtr, TX_FRAME_LENGTH); // Set the frame length
        XEmacPs_BdClearTxUsed(bdSetPtr); // Clear the used bit
        XEmacPs_BdSetLast(bdSetPtr); // Set the last bit (marks the last Tx frame)
    }

    // Debug statements
    #ifdef running_verbose
        xil_printf("SUCCESS\r\n");

        if(txOrRx == XEMACPS_RECV) {
            xil_printf("Enqueueing %u RxBds --- ", numBd);
        } else {
            xil_printf("Enqueueing %u TxBds --- ", numBd);
        }
    #endif

    // Enqueue numBd Bds
    Status = XEmacPs_BdRingToHw(bdRing, numBd, bdSetPtr);
    if(Status != XST_SUCCESS) {
        #ifdef running_verbose
            xil_printf("FAILURE\r\n");
        #endif
        return XST_FAILURE;
    }

    if(txOrRx == XEMACPS_SEND) {
        // Flush the TxBds from the cache if it is not coherent
        if(EmacPsInstancePtr->Config.IsCacheCoherent == 0) {
            Xil_DCacheFlushRange((UINTPTR)bdRing->BaseBdAddr, sizeof(XEmacPs_Bd)*TXBD_CNT);
        }
    }

    // Debug statements
    #ifdef running_verbose
        xil_printf("SUCCESS\r\n");
    #endif

    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* Dequeues and frees buffer descriptors to facilitate transmitting and/or
* receiving data.
*
* Valid txOrRx values: XEMACPS_RECV or XEMACPS_SEND
*
* @param    EmacPsInstancePtr - Pointer to the XEmacPs instance to configure
* @param    realloc - If the dequeued and freed Bds should be allocated and enqueued
* @param    txOrRx - If TxBds or RxBds are being allocated and enqueued
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note     Any dequeued Bds must then be freed IN THE SAME ORDER or the DMA will get MAD
*
****************************************************************************/
LONG BdRingDequeueFree(XEmacPs *EmacPsInstancePtr, u8 realloc, u8 txOrRx) {
    // Initialize local variables
    LONG Status;
    u32 numReady;
    XEmacPs_Bd *bdSetPtr;
    XEmacPs_BdRing *bdRing = (txOrRx == XEMACPS_RECV) ? &XEmacPs_GetRxRing(EmacPsInstancePtr)
                                                      : &XEmacPs_GetTxRing(EmacPsInstancePtr);

    // Debug statements
    #ifdef running_verbose
        if(txOrRx == XEMACPS_RECV) {
            xil_printf("\r\nDequeuing RxBds --- ");
        } else {
            xil_printf("\r\nDequeuing TxBds --- ");
        }
    #endif

    // Dequeue Bds if any are available
    if(txOrRx == XEMACPS_RECV) {
        numReady = XEmacPs_BdRingFromHwRx(bdRing, RXBD_CNT, &bdSetPtr);
    } else {
        numReady = XEmacPs_BdRingFromHwTx(bdRing, TXBD_CNT, &bdSetPtr);
    }
    if(numReady == 0) {
        #ifdef running_verbose
            xil_printf("NONE READY\r\n");
        #endif
        return XST_SUCCESS;
    }

    // Debug statements
    #ifdef running_verbose
        xil_printf("%u READY\r\n", numReady);
    #endif

    // Iterate over the dequeued Bds to save their data and reset their flags
    u32 bd_index;
    XEmacPs_Bd *curBd = bdSetPtr;
    for(bd_index = 0; bd_index < numReady; bd_index++) {
        // Debug statements
        #ifdef running_verbose
            if(txOrRx == XEMACPS_RECV) {
                xil_printf("Displaying Rx data: \r\n");

                // Print the frame length
                u32 length = XEmacPs_BdGetLength(curBd);
                xil_printf("\t- Length = %u\r\n", length);

                // Print the frame data
                char buf[64]; memset(&buf, 0, sizeof(buf));
                u32 data = *(u32 *)((u8*)((UINTPTR)(XEmacPs_BdGetBufAddr(curBd) & RXBD_ADDR_MASK)) + XEMACPS_HDR_SIZE);
                sprintf(buf, "\t- Data = 0x%08X\r\n", data);
                xil_printf("%s", buf);
            }
        #endif
      
        // Save the data if this is an Rx frame
        if(txOrRx == XEMACPS_RECV) {
            // Write the received data to BRAM
            Xil_Out32(bram_config->BaseAddress + BRAM_RX_OFFSET + rxdata_offset*sizeof(u32), 
                    *(u32 *)((u8*)((UINTPTR)(XEmacPs_BdGetBufAddr(curBd) & RXBD_ADDR_MASK)) + XEMACPS_HDR_SIZE));

            // Turn off the receive LED
            #ifdef MEM_ACCESS_PLUS_ETHERNET_TEST
                XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, ~STATUS_LED_MASK);
            #endif

            // Increment the write offset
            rxdata_offset++;
        }

        // Debug statements
        #ifdef running_verbose
            xil_printf("Clearing status bits --- ");
        #endif

        // Clear Bd status bits so the Bd can be used again
        if(txOrRx == XEMACPS_RECV) {
            // Clear the status bits
            XEmacPs_BdWrite(curBd, XEMACPS_BD_STAT_OFFSET, (u32)0x0);

            // Clear the ownership bit
            XEmacPs_BdWrite(curBd, XEMACPS_BD_ADDR_OFFSET,
                            XEmacPs_BdRead(curBd, XEMACPS_BD_ADDR_OFFSET) & ~XEMACPS_RXBUF_NEW_MASK);
        } else {
            // Clear the status bits but preserve the wrap and used bits
            if(XEmacPs_BdIsTxWrap(curBd)) {
                XEmacPs_BdSetStatus(curBd, XEMACPS_TXBUF_WRAP_MASK | XEMACPS_TXBUF_USED_MASK);
            } else {
                XEmacPs_BdSetStatus(curBd, XEMACPS_TXBUF_USED_MASK);
            }
        }

        // Debug statements
        #ifdef running_verbose
            xil_printf("SUCCESS\r\n");
        #endif

        // Increment the Bd pointer
        curBd++;
    }

    // Debug statements
    #ifdef running_verbose
        if(txOrRx == XEMACPS_RECV) {
            xil_printf("Freeing %u RxBds --- ", numReady);
        } else {
            xil_printf("Freeing %u TxBds --- ", numReady);
        }
    #endif
    
    // Free the processed Bds
    Status = XEmacPs_BdRingFree(bdRing, numReady, bdSetPtr);
    if(Status != XST_SUCCESS) {
        #ifdef running_verbose
            xil_printf("FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef running_verbose
        xil_printf("SUCCESS\r\n");
    #endif

    // If realloc != 0, realloc and reenqueue the freed Bds
    if(realloc) {
        Status = BdRingAllocEnqueue(EmacPsInstancePtr, numReady, txOrRx);
        if(Status != XST_SUCCESS) {
            return XST_FAILURE;
        }
    }

    // Decrement the corresponding frame counter variable to keep track of how many
    // frames still need to be processed
    if(txOrRx == XEMACPS_RECV) {
        FramesRx -= numReady;
    } else {
        FramesTx -= numReady;
    }

    return XST_SUCCESS;
}
