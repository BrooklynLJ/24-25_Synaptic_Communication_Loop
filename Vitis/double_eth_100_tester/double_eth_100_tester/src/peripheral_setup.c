/******************************************************************************
* Author: Isaac Towne
* Date Last Modified: 5/30/2025
******************************************************************************/

/****************************************************************************/
/**
*
* @file peripheral_setup.c
*
* Implements functions for GPIO and GPIO interrupt configuration and BRAM 
* configuration for use in dual_eth_spi_tester.c. 
*
*****************************************************************************/

/***************************** Include Files ********************************/
#include "dual_eth.h"

/****************************************************************************/
/**
*
* This function initializes the on-board LEDs, pushbuttons, and dipswitches as well as 
* external pins, one for a pushbutton that starts the test, three for status LEDs. 
* Interrupts are enabled for both the on-board and external pushbuttons.
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		None.
*
****************************************************************************/
int RunSetup() {
    // Initialize local variables
    XGpio_Config *led_config, *pushbutton_config, *dipswitches_config, *extbutton_config;
    
    // Debug statements
    #ifdef setup_verbose
        xil_printf("\r\nConfiguring LEDs --- ");
    #endif

    // Configure the LEDs
    Status = InitGpio(&leds, &led_config, LEDS_BASEADDR, FALSE, OUTPUT, 0);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Configuring pushbuttons --- ");
    #endif

    // Configure the pushbuttons
    Status = InitGpio(&pushbuttons, &pushbutton_config, PUSHBUTTONS_BASEADDR, FALSE, INPUT, 0);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Configuring pushbutton interrupts --- ");
    #endif

    // Configure pushbutton interrupts
    Status = InitGpioInterrupts(&pushbuttons, &pushbutton_config, &(Pushbutton_Intr_Handler), CHANNEL1);      
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Configuring dipswitches --- ");
    #endif

    // Configure the dipswitches
    Status = InitGpio(&dipswitches, &dipswitches_config, DIPSWITCHES_BASEADDR, FALSE, INPUT, 0);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Configuring external pushbutton and LEDs --- ");
    #endif

    // Configure the external pushbutton and LEDs
    Status = InitGpio(&extbutton, &extbutton_config, EXTBUTTON_BASEADDR, TRUE, INPUT, OUTPUT);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Configuring external pushbutton interrupts --- ");
    #endif

    // Configure the external pushbutton interrupts
    Status = InitGpioInterrupts(&extbutton, &extbutton_config, &(Extbutton_Intr_Handler), CHANNEL1);
    if(Status != XST_SUCCESS) {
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
* Initializes an AXI GPIO peripheral.
*
* @param    gpio_instance - Pointer to the GPIO instance to configure
* @param    gpio_config - Double pointer to the corresponding GPIO configuration struct
* @param    baseAddr - The base address of the GPIO instance (found in xparameters.h)
* @param    isDual - 0 to indicate single channel GPIO, 1 to indicate dual channel
* @param    channel1_dir - The data direction of channel 1 of the GPIO instance
* @param    channel2_dir - The data direction of channel 2 of the GPIO instance
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		None.
*
****************************************************************************/
int InitGpio(XGpio* gpio_instance, XGpio_Config** gpio_config, u32 baseAddr, u8 isDual,
    u32 channel1_dir, u32 channel2_dir) {
    // Look up the configuration
    *gpio_config = XGpio_LookupConfig(baseAddr);

    // Initialize the GPIO instance
    Status = XGpio_CfgInitialize(gpio_instance, *gpio_config, (*gpio_config)->BaseAddress);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("INITIALIZATION FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Set the data direction(s)
    XGpio_SetDataDirection(gpio_instance, CHANNEL1, channel1_dir);
    if(isDual) {
        XGpio_SetDataDirection(gpio_instance, CHANNEL2, channel2_dir);
    }

    // Perform a self test
    Status = XGpio_SelfTest(gpio_instance);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("SELFTEST FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    return XST_SUCCESS;
}

/****************************************************************************/
/**
*
* Initializes and enables the interrupts for an AXI GPIO peripheral.
*
* @param    gpio_instance - Pointer to the GPIO instance to configure
* @param    gpio_config - Double pointer to the corresponding GPIO configuration struct
* @param    intr_handler - Pointer to the interrupt handler function
* @param    channel - The channel interrupts will be enabled for
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		None.
*
****************************************************************************/
int InitGpioInterrupts(XGpio* gpio_instance, XGpio_Config** gpio_config, void* intr_handler, u32 channel) {
    // LEVEL 3 INTERRUPT CONFIG

    // Enable global interrupts for the GPIO instance
    XGpio_InterruptGlobalEnable(gpio_instance);

    // Enable interrupts for the desired channel of the GPIO instance
    if(channel == CHANNEL1)
        XGpio_InterruptEnable(gpio_instance, XGPIO_IR_CH1_MASK); 
    else if (channel == CHANNEL2)
        XGpio_InterruptEnable(gpio_instance, XGPIO_IR_CH2_MASK);
    else {
        #ifdef setup_verbose
            xil_printf("UNKNOWN CHANNEL ENTERED\r\n");
        #endif
        return XST_FAILURE;
    }

    // LEVEL 2 and 1 INTERRUPT CONFIG

    // Set up the interrupt system and link the interrupt handler
    Status = XSetupInterruptSystem(gpio_instance, intr_handler, (*gpio_config)->IntrId, 
                                (*gpio_config)->IntrParent, XINTERRUPT_DEFAULT_PRIORITY);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
        xil_printf("INTERRUPT SYSTEM SETUP FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Perform a self test
    Status = XGpio_SelfTest(gpio_instance);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("SELFTEST FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    return XST_SUCCESS;    
}

/****************************************************************************/
/**
*
* Initializes a BRAM controller/peripheral and writes NUM_TESTS 32-bit numbers to
* it to use as test values.
*
* @param    bram_instance - Pointer to the BRAM instance to configure
* @param    baseAddr - The base address of BRAM controller instance (found in xparameters.h)
*
* @return	XST_SUCCESS to indicate success, otherwise XST_FAILURE.
*
* @note		None.
*
****************************************************************************/
int InitBram(XBram* bram_instance, u32 baseAddr) {
    // Initialize local variables
    bram_config = XBram_LookupConfig(baseAddr);

    // Debug statements
    #ifdef setup_verbose
        xil_printf("\r\nConfiguring BRAM controller --- ");
    #endif

    // Initialize the BRAM instance
    Status = XBram_CfgInitialize(bram_instance, bram_config, bram_config->CtrlBaseAddress);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("BRAM INITIALZATION FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Perform a self test
    Status = XBram_SelfTest(bram_instance, 0);
    if(Status != XST_SUCCESS) {
        #ifdef setup_verbose
            xil_printf("BRAM SELFTEST FAILED\r\n");
        #endif
        return XST_FAILURE;
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");

        xil_printf("Writing test values --- ");
    #endif

    // Write 0s to clear the BRAM
    for(u8 addr = 0; addr < NUM_TESTS; addr++) {
        Xil_Out32(bram_config->BaseAddress + BRAM_TX_OFFSET + addr*sizeof(u32), 0);
        Xil_Out32(bram_config->BaseAddress + BRAM_RX_OFFSET + addr*sizeof(u32), 0);
    }

    // Test data will be structured as a 32 bit number with the most significant byte
    // being the last byte of the sending board's MAC address, the next byte
    // being the last byte of the destination board's MAC address, the next byte being
    // 61 (for ECE461), and the least significant byte being the which test number (0 to NUM_TESTS-1)
    for(u8 addr = 0; addr < NUM_TESTS; addr++) {

        u32 byte1 = ((u32)(0x0) | ((XGpio_DiscreteRead(&dipswitches, CHANNEL1) & 0x0F))) << 24;
        u32 byte2 = ((u32)(0x0) | ((XGpio_DiscreteRead(&dipswitches, CHANNEL1) & 0xF0) >> 4)) << 16;
        u32 byte3 = ((u32)(0x0) | (0x61)) << 8;
        u32 byte4 = (u32)(0x0) | addr;

        Xil_Out32(bram_config->BaseAddress + BRAM_TX_OFFSET + addr*sizeof(u32), byte1 | byte2 | byte3 | byte4);
    }

    // Debug statements
    #ifdef setup_verbose
        xil_printf("SUCCESS\r\n");
        
        // Print out the test values in hex
        char buf[64]; memset(&buf, 0, 64);
        for(u8 addr = 0; addr < NUM_TESTS; addr++) {
            sprintf(buf, "\t- Data %u = 0x%08X\r\n", addr, 
                Xil_In32(bram_config->BaseAddress + BRAM_TX_OFFSET + addr*sizeof(u32)));
            xil_printf("%s", buf);
        }

    #endif

    return XST_SUCCESS;
}