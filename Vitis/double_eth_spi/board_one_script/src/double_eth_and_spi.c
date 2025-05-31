/****************************************************************************/
/**
*
* @author Isaac Towne, Rose-Hulman Institute of Technology
*   - Modified from Xilinx's xemacps_intr_dma_example.
*
* @file double_eth_and_spi.c
*
* Date created: 1-1-25
* Date last modified: 5-30-25
*
* Implements the main testing scripts for the full SPI communication loop. 
* Functionality can be modified from a testing script to a functional communication
* script by changing the contents of the main while loop.
*
*****************************************************************************/

/***************************** Include Files ********************************/
#include "dual_spi_eth.h"
#include "xil_exception.h"

#include <xemacps.h>
#include <xemacps_bdring.h>
#include <xemacps_hw.h>
#include <xil_io.h>
#include <xil_types.h>
#include <xinterrupt_wrap.h>
#include <xparameters.h>
#include "xil_mmu.h"

#include <stdio.h>

/*************************** Constant Definitions ***************************/

/*
 * Buffer descriptors are allocated in uncached memory. The memory is made
 * uncached by setting the attributes appropriately in the MMU table.
 */
#define RXBD_SPACE_BYTES XEmacPs_BdRingMemCalc(XEMACPS_BD_ALIGNMENT, RXBD_CNT)
#define TXBD_SPACE_BYTES XEmacPs_BdRingMemCalc(XEMACPS_BD_ALIGNMENT, TXBD_CNT)

// Pushbutton masks
#define GPIO_BTNC_MASK 0x01
#define GPIO_BTND_MASK 0x02
#define GPIO_BTNL_MASK 0x04
#define GPIO_BTNR_MASK 0x08
#define GPIO_BTNU_MASK 0x10

/*************************** Variable Definitions ***************************/

EthernetFrame TxFrame;		/* Transmit buffer */
EthernetFrame RxFrame;		/* Receive buffer */

/*
 * Buffer descriptors are allocated in uncached memory. The memory is made
 * uncached by setting the attributes appropriately in the MMU table.
 * The minimum region for which attribute settings take effect is 2MB for
 * arm 64 variants(A53) and 1MB for the rest (R5 and A9). Hence the same
 * is allocated, even if not used fully by this example, to make sure none
 * of the adjacent global memory is affected.
 */
u8 bd_space[0x100000] __attribute__ ((aligned (0x100000))); // IGNORE THE ERROR ABOUT THE ALIGNMENT BEING TOO LARGE; IT IS OKAY

// Pointers to the memory space allocated for Rx and Tx buffer descriptors
u8 *RxBdSpacePtr;
u8 *TxBdSpacePtr;

/*
 * Counters to be incremented by callbacks
 */
volatile s32 FramesRx;		/* Frames have been received */
volatile s32 FramesTx;		/* Frames have been sent */
volatile s32 DeviceErrors;	/* Number of errors detected in the device */

// Data offset for data stored in BRAM
int txdata_offset;
int rxdata_offset;

// Counters for the number of frames sent and received
u8 num_sent = 0;
u8 num_received = 0;


XEmacPs_Bd BdTxTerminate __attribute__ ((aligned(64)));

XEmacPs_Bd BdRxTerminate __attribute__ ((aligned(64)));

// The version of the GEM (Gigabit Ethernet Module)
u32 GemVersion;

// Flags for controlling the program
u8 sendPacket = 0; // Send data over Ethernet
u8 endProgram = 0; // End the program
u8 start_test = 0; // Start the test

// Buffers for reading and writing over SPI (ASSUMES THAT ONLY 32-bit VALUES ARE SENT!!!)
u8 rbuf[4];
u8 wbuf[4];

// GPIO instances
XGpio leds, dipswitches, pushbuttons, extbutton, spiflags;

// BRAM instances
XBram bram;
XBram_Config* bram_config;

// SPI instances
XSpiPs spi_peripheral, spi_controller;

LONG Status; // Used instead of making multiple local variables

// If the external button has been pressed
u8 isPressed = 0;

// If a button on the ZedBoard has been pressed
u8 isPushbuttonPressed = 0;

// SPI flags
u8 PeripheralTransferInProgress = FALSE; // Used to track if the peripheral SPI device is active
u8 ControllerTransferInProgress = FALSE; // Used to track if the controller SPI device is active
u8 StartMISOTransfer = FALSE; // Flag for if data should be read by a controller over SPI
u8 StartMOSITransfer = FALSE; // Flag for if data should be read by a peripheral over SPI

/*************************** Function Prototypes ****************************/

/*
 * Example
 */
LONG DoubleEthSpiSetup(XEmacPs *EmacPsInstancePtr);

LONG DoubleEthSpiTest(XEmacPs *EmacPsInstancePtr);

/*
 * Interrupt setup and Callbacks for examples
 */
static void XEmacPsSendHandler(void *Callback);
static void XEmacPsRecvHandler(void *Callback);
static void XEmacPsErrorHandler(void *Callback, u8 direction, u32 word);

static void SpiPs_Peripheral_StatusHandler(void *Callback, u32 StatusEvent, u32 ByteCount);
static void SpiPs_Controller_StatusHandler(void *Callback, u32 StatusEvent, u32 ByteCount);

/*
 * Utility routines
 */
static LONG EmacPsResetDevice(XEmacPs *EmacPsInstancePtr);
void XEmacPs_SetMdioDivisor(XEmacPs *InstancePtr, XEmacPs_MdcDiv Divisor);

/****************************************************************************/
/**
*
* The main function for the Ethernet and SPI testing script.
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
****************************************************************************/
int main(void)
{
    // Debug statements
    #ifdef setup_verbose
        xil_printf("-------- Starting test setup --------\r\n");
    #endif

    // Configure GPIO peripherals and interrupts
    Status = RunSetup();
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    /* REMOVE THE FOLLOWING SECTION WHEN ADDING IN THE ACTUAL SYNAPTIC MODULE */

    // Initialize the BRAM for storing values and results
    Status = InitBram(&bram, BRAM_BASEADDR);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Initialize the peripheral SPI interface (for when acting as the synaptic module)
    Status = InitSpiPs(&spi_peripheral, SPI_PERIPHERAL_BASEADDR, (void *) SpiPs_Peripheral_StatusHandler, FALSE);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    /* END OF SECTION TO REMOVE */

    // Initialize the controller SPI interface (acting as the Ethernet MAC/PHY chip)
    Status = InitSpiPs(&spi_controller, SPI_CONTROLLER_BASEADDR, (void *) SpiPs_Controller_StatusHandler, TRUE);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Call the setup and testing procedure
	Status = DoubleEthSpiSetup(&EmacPsInstance);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

    // Debug statements
    #ifdef teardown_verbose
	    xil_printf("\r\nProgram finished successfully\r\n");
    #endif
    
    // Turn on one of the LEDs on the ZedBoard to indicate test completion
    XGpio_DiscreteWrite(&leds, 1, 0x80);
    
	return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* This function demonstrates the usage of the EmacPs driver by sending by
* sending and receiving frames in interrupt driven DMA mode.
*
* @param	EmacPsInstancePtr is a pointer to the instance of the EmacPs driver.
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
*****************************************************************************/
LONG DoubleEthSpiSetup(XEmacPs *EmacPsInstancePtr)
{
	LONG Status;

	/*************************************/
	/* Setup device for first-time usage */
	/*************************************/

    // Initialize the Ethernet module and assign interrupt handlers
	Status = InitGigabitEth(EmacPsInstancePtr, EMACPS_BASEADDR,
                            (void *)XEmacPsSendHandler,
                            (void *)XEmacPsRecvHandler,
                            (void *)XEmacPsErrorHandler);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

	// Set the source/local MAC address
    Status = SetLocalMAC(EmacPsInstancePtr);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    
    // Set the destination MAC address
    Status = SetDestinationMAC();
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
    
    // THIS PART WON'T BE IN AN EXTRA FUNCTION

	/* Gem IP version on Zynq-7000 */
	Xil_SetTlbAttributes((INTPTR)bd_space, DEVICE_MEMORY);

	/* Allocate Rx and Tx BD space each */
	RxBdSpacePtr = &(bd_space[0]);
	TxBdSpacePtr = &(bd_space[0x10000]);

    // Initialize the RxBd and TxBd rings
    Status = InitBdRing(EmacPsInstancePtr, (UINTPTR)RxBdSpacePtr, (UINTPTR)&RxFrame,
             sizeof(RxFrame)/sizeof(char), RXBD_CNT, XEMACPS_RECV);
    if(Status != XST_SUCCESS)
        return XST_FAILURE;

    Status = InitBdRing(EmacPsInstancePtr, (UINTPTR)TxBdSpacePtr, (UINTPTR)&TxFrame,
             sizeof(TxFrame)/sizeof(char), TXBD_CNT, XEMACPS_SEND);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }
 
    // Set the Ethernet module to loopback mode
    XEmacPs_SetMdioDivisor(EmacPsInstancePtr, MDC_DIV_224); // For communication with the PHY
    EmacpsDelay(1);

    EmacPsUtilConfigurePhy(EmacPsInstancePtr, EMACPS_LOOPBACK_SPEED);  // Set speed to 100 Mbps
    XEmacPs_SetOperatingSpeed(EmacPsInstancePtr, EMACPS_LOOPBACK_SPEED);
    
    // Level 1 and 2 interrupt setup
	Status = XSetupInterruptSystem(EmacPsInstancePtr, &XEmacPs_IntrHandler,
				       EmacPsInstancePtr->Config.IntrId,
				       EmacPsInstancePtr->Config.IntrParent,
				       XINTERRUPT_DEFAULT_PRIORITY);

	// Start the Ethernet module
	XEmacPs_Start(EmacPsInstancePtr);

    // Loop until the center button is pressed
    while(!endProgram) {

    // Debug statements
    #ifdef setup_verbose
        xil_printf("\r\n-------- PUSH BUTTON TO START TEST --------\r\n");
    #endif

    // Wait for the start button to be pushed or the program to be ended
    while(!start_test && !endProgram) {}
    
    // If the program was ended
    if(endProgram) {
        break;
    }

    // Reset start_test
    start_test = 0;
    
	/*
	 * Run the EmacPs DMA Single Frame Interrupt example
	 */
    
    // Debug statements
    #ifdef running_verbose
        xil_printf("\r\n-------- Starting the test --------\r\n");
    #endif

    // Status = MultiFrameTest1(&EmacPsInstance);
    Status = DoubleEthSpiTest(&EmacPsInstance);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef teardown_verbose
        if(!endProgram) {
	    xil_printf("Successfully ran the test\r\n\r\n");
        }
    #endif
}
	/*
	 * Disable the interrupts for the EmacPs device
	 */
	XDisconnectInterruptCntrl(EmacPsInstancePtr->Config.IntrId,
				  EmacPsInstancePtr->Config.IntrParent);

	/*
	 * Stop the device
	 */
	XEmacPs_Stop(EmacPsInstancePtr);

	return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* This is the testing function that causes NUM_TESTS 32-bit values to be sent
* between Board 1 and Board 2 to emulate the sending of data between synaptic
* modules. Data is sent from BRAM on Board 2, over SPI to Board 1, over Ethernet
* to Board 2, and back to Board 1 over SPI to be stored in BRAM.
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
****************************************************************************/
LONG DoubleEthSpiTest(XEmacPs *EmacPsInstancePtr) {
    // Clear variables shared with callbacks
    FramesRx = 0;               // Number of Rx frames to be processed
    FramesTx = 0;               // Number of Tx frames to be processed
    DeviceErrors = 0;           // Number of device errors

    txdata_offset = 0;          // Memory offset for reading values from BRAM to send
    rxdata_offset = 0;          // Memory offset for writing received values to BRAM

    num_sent = 0;               // Total number of frames sent
    num_received = 0;           // Total number of frames received

    sendPacket = 0;             // Flag for if a data packet should be sent

    // Clear the RxFrame before use
    EmacPsUtilFrameMemClear(&RxFrame);

    // The buffer storing or receiving frame data CANNOT BE IN A CACHE
	if (EmacPsInstancePtr->Config.IsCacheCoherent == 0) {
		Xil_DCacheFlushRange((UINTPTR)&RxFrame, sizeof(EthernetFrame));
	}

    // RxBd allocation and enqueuing to hardware
    Status = BdRingAllocEnqueue(EmacPsInstancePtr, RXBD_CNT, XEMACPS_RECV);

    // Begin the testing loop - it continues while there are trials remaining or frames to process
    while(!endProgram && (num_sent < NUM_TESTS || num_received < NUM_TESTS || FramesRx || FramesTx)) {

        // If there are Rx frames to process, dequeue and free the frames
        if(FramesRx) {
            Status = BdRingDequeueFree(EmacPsInstancePtr, 1, XEMACPS_RECV);
            if(Status != XST_SUCCESS) {
                return XST_FAILURE;
            }

            sendPacket = 1;
        }

        // If there are Tx frames to process, dequeue and free the frames
        if(FramesTx) {
            Status = BdRingDequeueFree(EmacPsInstancePtr, 0, XEMACPS_SEND);
            if(Status != XST_SUCCESS) {
                return XST_FAILURE;
            }

            // USED FOR TESTING - ONCE BOARD 1 SENDS OVER ETHERNET TO BOARD 2, 
            // IT RAISES THE MOSI_DATA_READY FLAG TO ACT AS BOARD 2'S SYNAPTIC
            // MODULE
            StartMOSITransfer = TRUE;
        }

        // USED FOR TESTING WHEN BOARD 1 IS ACTING AS BOARD 2'S SYNAPTIC MODULE
        if(StartMOSITransfer == TRUE && num_received < NUM_TESTS) {

            // Disable the flag
            StartMOSITransfer = FALSE;

            // Debug statements
            #ifdef running_verbose
                xil_printf("Toggling MOSI FLAG\r\n");
            #endif

            // Toggle the status LED for the oscilloscope to pick up
            XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, STATUS_LED_MASK);

            // Toggle the data ready signal
            XGpio_DiscreteWrite(&spiflags, SPI_MOSI_FLAG_CHANNEL, 0x1);

            // Set the transfer in progress flag
            PeripheralTransferInProgress = TRUE;

            // Start reading data from Board 2 over SPI
            Status = XSpiPs_Transfer(&spi_peripheral, rbuf, rbuf, sizeof(rbuf));
            if(Status != XST_SUCCESS) {
                #ifdef running_verbose
                    xil_printf("SPI PERIPHERAL TRANSFER FAILED\r\n");
                #endif
                return XST_FAILURE;
            }

            // Wait for the transmission to finish
            while(PeripheralTransferInProgress) {}

            // Disable the MOSI_DATA_READY flag
            XGpio_DiscreteWrite(&spiflags, SPI_MOSI_FLAG_CHANNEL, 0x0);

            // Store the results
            Xil_Out32(bram_config->BaseAddress + BRAM_RX_OFFSET + rxdata_offset*sizeof(u32), *(u32*)(rbuf));

            // Turn off the status LED
            XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, ~STATUS_LED_MASK);

            // Increment the write offset and number of received frames
            rxdata_offset++;
            num_received++;
        }

        // If data should be read from the SPI peripheral and set to Board 2 over Ethernet. The EmacPsInstancePtr->TxBdRing.FreeCnt > 1
        // line to make sure there is at least one free TxBd because in Gigabit mode, a common bug is double-sending if there isn't an
        // extra TxBd free
        if(EmacPsInstancePtr->TxBdRing.FreeCnt > 1 && StartMISOTransfer == TRUE && sendPacket == 1 && num_sent < NUM_TESTS) {
            sendPacket = 0;

            // Raise the TX LED and read from SPI
            XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, STATUS_LED_MASK);

            // Debug statements
            #ifdef running_verbose
                xil_printf("Getting data from SPI --- ");
            #endif

            ControllerTransferInProgress = TRUE; // Set the transfer in progress flag
            
            // Receive data over SPI
            Status = XSpiPs_Transfer(&spi_controller, wbuf, rbuf, sizeof(rbuf));
            if(Status != XST_SUCCESS) {
                #ifdef running_verbose
                    xil_printf("SPI TRANSFER FAILED\r\n");
                #endif
                return XST_FAILURE;
            }

            // Wait for the transfer to finish
            while(ControllerTransferInProgress) {}

            // Debug statements
            #ifdef running_verbose
                xil_printf("SUCCESS\r\n");
            #endif

            // Set up the Ethernet frame using the data received via SPI
            TxFrameSetup(EmacPsInstancePtr, DestinationMAC, PAYLOAD_SIZE, rbuf);

            // Allocate and enqueue the needed TxBds
            Status = BdRingAllocEnqueue(EmacPsInstancePtr, 1, XEMACPS_SEND);
            if(Status != XST_SUCCESS) {
                return XST_FAILURE;
            }

            // Transmit the data
            XEmacPs_Transmit(EmacPsInstancePtr);
            
            // Increment the number sent counter
            num_sent++;
        }
    }

    // Clean up any remaining frames to be processed
    while(!endProgram && (FramesRx || FramesTx)) {

        // Dequeue and free any Rx frames
        if(FramesRx) {
            Status = BdRingDequeueFree(EmacPsInstancePtr, 1, XEMACPS_RECV);
            if(Status != XST_SUCCESS) {
                return XST_FAILURE;
            }
        }

        // Dequeue and free any Tx frames
        if(FramesTx) {
            Status = BdRingDequeueFree(EmacPsInstancePtr, 0, XEMACPS_SEND);
            if(Status != XST_SUCCESS) {
                return XST_FAILURE;
            }
        }
    }

    // Debug statements
    #ifdef teardown_verbose
        xil_printf("\r\n-------- Results --------\r\n");
    #endif

    // Print the received data from BRAM to check it is right
    char buf[64];

    xil_printf("\r\nDisplaying received data:\r\n");
    for(u8 addr = 0; addr < NUM_TESTS; addr++) {
        sprintf(buf, "\t- Data %u = 0x%08X\r\n", addr, Xil_In32(bram_config->BaseAddress + BRAM_RX_OFFSET + addr*sizeof(u32)));
        xil_printf("%s", buf);
    }

    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* This the interrupt handler for the SPI peripheral. All interrupt disabling,
* clearing, and reenabling is handled by the xspips driver.
*
* @param	Callback is the pointer to the instance of the XSpiPs device.
* @param    StatusEvent is the type of event the instance went through
* @param    ByteCount is the number of bytes received/transmitted by the device
*
* @return	None.
*
*****************************************************************************/
// The interrupt disabling, clearing, and reenabling is all handled by the xspips driver!
static void SpiPs_Peripheral_StatusHandler(void *Callback, u32 StatusEvent, u32 ByteCount) {

    // Show that there isn't a transfer in progress anymore regardless of the status event (most basic status handler)
    PeripheralTransferInProgress = FALSE;
}

/****************************************************************************/
/**
*
* This the interrupt handler for the SPI controller. All interrupt disabling,
* clearing, and reenabling is handled by the xspips driver.
*
* @param	Callback is the pointer to the instance of the XSpiPs device.
* @param    StatusEvent is the type of event the instance went through
* @param    ByteCount is the number of bytes received/transmitted by the device
*
* @return	None.
*
*****************************************************************************/
static void SpiPs_Controller_StatusHandler(void *Callback, u32 StatusEvent, u32 ByteCount) {
    
    // Show that there isn't a transfer in progress anymore regardless of the status event (most basic status handler)
    ControllerTransferInProgress = FALSE;
}

/**
* The EmacPs system has one massive interrupt handler that is called whenever
* any Ethernet related interrupt occurs (I believe it is the ethernet_int signal
* that triggers it). From there, the interrupt is processed, the interrupt bit is
* cleared, and then the corresponding status bits are set. The big interrupt
* handler also calls the correct sub handler (the transmit handler, receive handler,
* or error handler) that were defined when setting up the EmacPs instance.
*
* All you need to do is disable the interrupts by writing a 1 to the relevant bit in 
* the intr_dis (interrupt disable) register, clear the relevant status bits in the
* the tx_status or rx_status register, and then reenable the interrupts by writing a 1
* to the relevant bit in the intr_en (interrupt enable) register. The intr_status
* register bits are cleared by writing a 1 to the register within the massive interrupt
* handler (handled by the EmacPs driver)
*/

/****************************************************************************/
/**
*
* This the Transmit handler callback function and will increment a shared
* counter that can be shared by the main thread of operation.
*
* @param	Callback is the pointer to the instance of the EmacPs device.
*
* @return	None.
*
* @note		None.
*
*****************************************************************************/
static void XEmacPsSendHandler(void *Callback)
{
	XEmacPs *EmacPsInstancePtr = (XEmacPs *) Callback;
    u32 reg;

	// Disable the Tx-related interrupts
	XEmacPs_IntDisable(EmacPsInstancePtr, (XEMACPS_IXR_TXCOMPL_MASK |
					       XEMACPS_IXR_TX_ERR_MASK));

	// Toggle the status LED
    XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, ~STATUS_LED_MASK);
        
    // Write a 1 to the tx_status register's tx_complete bit to clear it
    reg = XEmacPs_ReadReg(EmacPsInstancePtr->Config.BaseAddress,
			      XEMACPS_TXSR_OFFSET);
	XEmacPs_WriteReg(EmacPsInstancePtr->Config.BaseAddress,
			 XEMACPS_TXSR_OFFSET,
			 reg | XEMACPS_TXSR_TXCOMPL_MASK);
	
    // Reenable the Tx-related interrupts
    XEmacPs_IntEnable(EmacPsInstancePtr, (XEMACPS_IXR_TXCOMPL_MASK |
                XEMACPS_IXR_TX_ERR_MASK));

	// Increment FramesTx to indicate another frame has been transmitted
	FramesTx++;
}

/****************************************************************************/
/**
*
* This is the Receive handler callback function and will increment a shared
* counter that can be shared by the main thread of operation.
*
* @param	Callback is a pointer to the instance of the EmacPs device.
*
* @return	None.
*
* @note		None.
*
*****************************************************************************/
static void XEmacPsRecvHandler(void *Callback)
{
	XEmacPs *EmacPsInstancePtr = (XEmacPs *) Callback;
    u32 reg;

	// Disable the Rx-related interrupts
	XEmacPs_IntDisable(EmacPsInstancePtr, (XEMACPS_IXR_FRAMERX_MASK |
					       XEMACPS_IXR_RX_ERR_MASK));

    // Toggle the status LED
    XGpio_DiscreteWrite(&extbutton, EXTBUTTON_OUTPUT_CHANNEL, STATUS_LED_MASK);

    // Clear the frame_recd bit in the rx_status register by writing a 1 to it
    reg = XEmacPs_ReadReg(EmacPsInstancePtr->Config.BaseAddress, XEMACPS_RXSR_OFFSET);
    XEmacPs_WriteReg(EmacPsInstancePtr->Config.BaseAddress, XEMACPS_RXSR_OFFSET,
        reg | XEMACPS_RXSR_FRAMERX_MASK);

    // Reenable the Rx-related interrupts
    XEmacPs_IntEnable(EmacPsInstancePtr, (XEMACPS_IXR_FRAMERX_MASK |
                        XEMACPS_IXR_RX_ERR_MASK));
	
    // Increment FramesRx to indicate another frame has been received
	FramesRx++;
    num_received++; // Increment the num_received counter

    // Flush the Ethernet frame from the cache if it isn't coherent
	if (EmacPsInstancePtr->Config.IsCacheCoherent == 0) {
		Xil_DCacheInvalidateRange((UINTPTR)&RxFrame, sizeof(EthernetFrame));
	}
}

/****************************************************************************/
/**
*
* Interrupt handler for the on-board pushbuttons
*
* @param    baseaddr_p - Base address of what invoked the interrupt
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		Interrupts are high-level, not rising-edge.
*
****************************************************************************/
void Pushbutton_Intr_Handler(void *baseaddr_p) {

    XGpio *InstancePtr = (XGpio *) baseaddr_p;

    // Disable interrupts on the channel
    XGpio_InterruptDisable(InstancePtr, XGPIO_IR_CH1_MASK);

    // Ignore additional button presses
    if((XGpio_InterruptGetStatus(InstancePtr) & XGPIO_IR_CH1_MASK) != XGPIO_IR_CH1_MASK) { return; }

    // The interrupt will change when the button triggers on both edges, treat only btn_value = 1 as active

    // Read the value of the button (should be 0 if pressed)
    u8 button_data = XGpio_DiscreteRead(InstancePtr, CHANNEL1);
       
    if(button_data != 0 && isPushbuttonPressed == 1) {
        // Debounce on release
        isPushbuttonPressed = 0;
        for(int i = 0; i < 2000000; i++);
    }

    if(button_data != 0 && isPushbuttonPressed == 0) {
        // Debounce on press
        isPushbuttonPressed = 1;
        for(int i = 0; i < 2000000; i++);

        // End the program if the center button is pressed
        if(button_data & GPIO_BTNC_MASK) {
            endProgram = 1;
        }
    }

    // Clear and reenable interrupts
    XGpio_InterruptClear(InstancePtr, XGPIO_IR_CH1_MASK);
    XGpio_InterruptEnable(InstancePtr, XGPIO_IR_CH1_MASK);
}

/****************************************************************************/
/**
*
* Interrupt handler for the external pushbutton
*
* @param    baseaddr_p - Base address of what invoked the interrupt
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		Interrupts are high-level, not rising-edge.
*
****************************************************************************/
void Extbutton_Intr_Handler(void *baseaddr_p) {

    // Get the instance pointer for the XGpio object from the callback pointer
    XGpio *InstancePtr = (XGpio *) baseaddr_p;

    // Disable the interrupts for the input channel
    XGpio_InterruptDisable(InstancePtr, EXTBUTTON_INTR_CHANNEL);

    // Ignore other button presses (Make sure this is the button press we actually care about)
    if((XGpio_InterruptGetStatus(InstancePtr) & EXTBUTTON_INTR_CHANNEL) != EXTBUTTON_INTR_CHANNEL) { return; }

    // Read the value of the button (should be 0 if pressed)
    u8 button_data = XGpio_DiscreteRead(InstancePtr, EXTBUTTON_INPUT_CHANNEL);
       
    if(button_data == 1 && isPressed == 1) {
        // Debounce on release
        isPressed = 0;
        for(int i = 0; i < 2000000; i++);
    }

    if(button_data == 0 && isPressed == 0) {
        // Debounce on press
        isPressed = 1;
        for(int i = 0; i < 2000000; i++);
        
        // Start the test
        start_test = 1;
    }
    
    // Clear and reenable the interrupt
    XGpio_InterruptClear(InstancePtr, EXTBUTTON_INTR_CHANNEL);
    XGpio_InterruptEnable(InstancePtr, EXTBUTTON_INTR_CHANNEL);
}

/****************************************************************************/
/**
*
* Interrupt handler for the SPI MISO_DATA_READY and MOSI_DATA_READY signals
*
* @param    baseaddr_p - Base address of what invoked the interrupt
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		Interrupts are high-level, not rising-edge.
*
****************************************************************************/
void SpiFlags_Intr_Handler(void *baseaddr_p) {
    
    // Get the instance pointer for the XGpio object from the callback pointer
    XGpio *InstancePtr = (XGpio *) baseaddr_p;

    // Disable the interrupts for the input channel
    XGpio_InterruptDisable(InstancePtr, SPI_MISO_INTR_CHANNEL);

    // Ignore other button presses (Make sure this is the button press we actually care about)
    if((XGpio_InterruptGetStatus(InstancePtr) & SPI_MISO_INTR_CHANNEL) != SPI_MISO_INTR_CHANNEL) { return; }

    // Read the value of the data ready signal
    u8 data = XGpio_DiscreteRead(InstancePtr, SPI_MISO_FLAG_CHANNEL);
       
    // If the data ready line is high and a transfer isn't occurring, start a transfer
    if((data & DATA_READY_MASK) && StartMISOTransfer == FALSE) {
        StartMISOTransfer = TRUE;
        sendPacket = 1;
    }

    // Reset the value of StartMISOTransfer
    if(!(data & DATA_READY_MASK) && StartMISOTransfer == TRUE) {
        StartMISOTransfer = FALSE;
    }
    
    // Clear and reenable the interrupt
    XGpio_InterruptClear(InstancePtr, SPI_MISO_INTR_CHANNEL);
    XGpio_InterruptEnable(InstancePtr, SPI_MISO_INTR_CHANNEL);
}

/****************************************************************************/
/**
*
* This is the Error handler callback function and this function increments
* the error counter so that the main thread knows the number of errors.
*
* @param	Callback is the callback function for the driver. This
*		parameter is not used in this example.
* @param	Direction is passed in from the driver specifying which
*		direction error has occurred.
* @param	ErrorWord is the status register value passed in.
*
* @return	None.
*
* @note		Unmodified.
*
*****************************************************************************/
static void XEmacPsErrorHandler(void *Callback, u8 Direction, u32 ErrorWord)
{
	XEmacPs *EmacPsInstancePtr = (XEmacPs *) Callback;

	/*
	 * Increment the counter so that main thread knows something
	 * happened. Reset the device and reallocate resources ...
	 */
	DeviceErrors++;

	switch (Direction) {
		case XEMACPS_RECV:
			if (ErrorWord & XEMACPS_RXSR_HRESPNOK_MASK) {
				EmacPsUtilErrorTrap("Receive DMA error");
			}
			if (ErrorWord & XEMACPS_RXSR_RXOVR_MASK) {
				EmacPsUtilErrorTrap("Receive over run");
			}
			if (ErrorWord & XEMACPS_RXSR_BUFFNA_MASK) {
				EmacPsUtilErrorTrap("Receive buffer not available");
			}
			break;
		case XEMACPS_SEND:
			if (ErrorWord & XEMACPS_TXSR_HRESPNOK_MASK) {
				EmacPsUtilErrorTrap("Transmit DMA error");
			}
			if (ErrorWord & XEMACPS_TXSR_URUN_MASK) {
				EmacPsUtilErrorTrap("Transmit under run");
			}
			if (ErrorWord & XEMACPS_TXSR_BUFEXH_MASK) {
				EmacPsUtilErrorTrap("Transmit buffer exhausted");
			}
			if (ErrorWord & XEMACPS_TXSR_RXOVR_MASK) {
				EmacPsUtilErrorTrap("Transmit retry excessed limits");
			}
			if (ErrorWord & XEMACPS_TXSR_FRAMERX_MASK) {
				EmacPsUtilErrorTrap("Transmit collision");
			}
			if (ErrorWord & XEMACPS_TXSR_USEDREAD_MASK) {
				EmacPsUtilErrorTrap("Transmit buffer not available");
			}
			break;
	}
	/*
	 * Bypassing the reset functionality as the default tx status for q0 is
	 * USED BIT READ. so, the first interrupt will be tx used bit and it resets
	 * the core always.
	 */
	if (GemVersion == 2) {
		EmacPsResetDevice(EmacPsInstancePtr);
	}
}

/****************************************************************************/
/**
* This function resets the device but preserves the options set by the user.
*
* The descriptor list could be reinitialized with the same calls to
* XEmacPs_BdRingClone() as used in main(). Doing this is a matter of
* preference.
* In many cases, an OS may have resources tied up in the descriptors.
* Reinitializing in this case may bad for the OS since its resources may be
* permamently lost.
*
* @param	EmacPsInstancePtr is a pointer to the instance of the EmacPs
*		driver.
*
* @return	XST_SUCCESS if successful, else XST_FAILURE.
*
* @note		Unmodified.
*
*****************************************************************************/
static LONG EmacPsResetDevice(XEmacPs *EmacPsInstancePtr)
{
	LONG Status = 0;
	u8 MacSave[6];
	u32 Options;
	XEmacPs_Bd BdTemplate;

	/*
	 * Stop device
	 */
	XEmacPs_Stop(EmacPsInstancePtr);

	/*
	 * Save the device state
	 */
	XEmacPs_GetMacAddress(EmacPsInstancePtr, &MacSave, 1);
	Options = XEmacPs_GetOptions(EmacPsInstancePtr);

	/*
	 * Stop and reset the device
	 */
	XEmacPs_Reset(EmacPsInstancePtr);

	/*
	 * Restore the state
	 */
	XEmacPs_SetMacAddress(EmacPsInstancePtr, &MacSave, 1);
	Status |= XEmacPs_SetOptions(EmacPsInstancePtr, Options);
	Status |= XEmacPs_ClearOptions(EmacPsInstancePtr, ~Options);
	if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap("Error restoring state after reset");
		return XST_FAILURE;
	}

	/*
	 * Setup callbacks
	 */
	Status = XEmacPs_SetHandler(EmacPsInstancePtr,
				    XEMACPS_HANDLER_DMASEND,
				    (void *) XEmacPsSendHandler,
				    EmacPsInstancePtr);
	Status |= XEmacPs_SetHandler(EmacPsInstancePtr,
				     XEMACPS_HANDLER_DMARECV,
				     (void *) XEmacPsRecvHandler,
				     EmacPsInstancePtr);
	Status |= XEmacPs_SetHandler(EmacPsInstancePtr, XEMACPS_HANDLER_ERROR,
				     (void *) XEmacPsErrorHandler,
				     EmacPsInstancePtr);
	if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap("Error assigning handlers");
		return XST_FAILURE;
	}

	/*
	 * Setup RxBD space.
	 *
	 * We have already defined a properly aligned area of memory to store
	 * RxBDs at the beginning of this source code file so just pass its
	 * address into the function. No MMU is being used so the physical and
	 * virtual addresses are the same.
	 *
	 * Setup a BD template for the Rx channel. This template will be copied
	 * to every RxBD. We will not have to explicitly set these again.
	 */
	XEmacPs_BdClear(&BdTemplate);

	/*
	 * Create the RxBD ring
	 */
	Status = XEmacPs_BdRingCreate(&(XEmacPs_GetRxRing
					(EmacPsInstancePtr)),
				      (UINTPTR) RxBdSpacePtr,
				      (UINTPTR) RxBdSpacePtr,
				      XEMACPS_BD_ALIGNMENT,
				      RXBD_CNT);
	if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap
		("Error setting up RxBD space, BdRingCreate");
		return XST_FAILURE;
	}

	Status = XEmacPs_BdRingClone(&
				     (XEmacPs_GetRxRing(EmacPsInstancePtr)),
				     &BdTemplate, XEMACPS_RECV);
	if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap
		("Error setting up RxBD space, BdRingClone");
		return XST_FAILURE;
	}

	/*
	 * Setup TxBD space.
	 *
	 * Like RxBD space, we have already defined a properly aligned area of
	 * memory to use.
	 *
	 * Also like the RxBD space, we create a template. Notice we don't set
	 * the "last" attribute. The examples will be overriding this
	 * attribute so it does no good to set it up here.
	 */
	XEmacPs_BdClear(&BdTemplate);
	XEmacPs_BdSetStatus(&BdTemplate, XEMACPS_TXBUF_USED_MASK);

	/*
	 * Create the TxBD ring
	 */
	Status = XEmacPs_BdRingCreate(&(XEmacPs_GetTxRing
					(EmacPsInstancePtr)),
				      (UINTPTR) TxBdSpacePtr,
				      (UINTPTR) TxBdSpacePtr,
				      XEMACPS_BD_ALIGNMENT,
				      TXBD_CNT);
	if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap
		("Error setting up TxBD space, BdRingCreate");
		return XST_FAILURE;
	}
	Status = XEmacPs_BdRingClone(&
				     (XEmacPs_GetTxRing(EmacPsInstancePtr)),
				     &BdTemplate, XEMACPS_SEND);
	if (Status != XST_SUCCESS) {
		EmacPsUtilErrorTrap
		("Error setting up TxBD space, BdRingClone");
		return XST_FAILURE;
	}

	/*
	 * Restart the device
	 */
	XEmacPs_Start(EmacPsInstancePtr);

	return XST_SUCCESS;
}