# 24-25_Synaptic_Communication_Loop
This repo contains Vivado and Vitis projects concerning the Ethernet-SPI communication loop for communication between system units. Testing scripts for Ethernet communication between two boards, as well as the full Ethernet-SPI communication loop, are included. There are also backups of the code for the full loop and code for Gigabit Ethernet communication between two boards, just in case changes made while documenting the projects caused any issues. The diagram for the full communication loop, as it is currently implemented, is shown below:

![The flowchart for the full communication loop](./Documents/Synaptic%20Module%20and%20Eth%20Flowchart.png)

# [STEP 1] Vivado Project Setup & Synthesis

>[!TIP]
> We recommend the team use the **same** and **latest** version of Vivado.
 
For Vivado installations you can follow the [Vivado Installation Research Memo](./Documents/Research%20Memo%20-%20Installing%20and%20Using%20Vivado%20and%20Vitis.pdf) (it should be easily adaptable to the latest Vivado version) <br>
If you followed the Research memo for installation then you should already have the correct board files. If not, you can just look at the *Installing Board Files* section.

## Project Synthesis

Open any of the .xpr files found in the [Vivado](./Vivado/) folder. The full communication loop is [here](./Vivado/double_eth_and_spi), and the Ethernet only project is [here](./Vivado/double_board_eth_bram_100). These tests were all
done with Xilinx ZedBoards, so ensure the project is set to use the 'ZedBoard' project part.

> [!IMPORTANT]
> Ensure all Vivado IPs are updated to your version of Vivado. This can be done automatically by clicking on the un-updated IP and looking at the bottom of Vivado and click the **Update IP** button

Now you should not see any errors and should be ready to synthesize the project for the ZedBoard.

You can now generate a Bitstream file by clicking the `Generate Bitsream` in the tab on the left menu. 
**Be sure to say Yes to the Synthesize and Implement before generating Bitstream option**

Now go to `File->Export Hardware`, making sure to include the bitstream. This generates the necessary .xsa files used to create platform objects in Vitis.

> [!NOTE]
> If you are not familiar with using Vivado's environment you can follow my [Research Memo](./Documents/Research%20Memo%20-%20Installing%20and%20Using%20Vivado%20and%20Vitis.pdf).

# [STEP 2] Vitis Workspace Setup & Programming

The Vitis workspace for the full communication loop, including some under-development code discussed later, is [here](./Vitis/double_eth_spi), and the Ethernet only project's workspace is [here](./Vitis/double_eth_100_tester).

>[!WARNING]
> A possible issue with using Vitis workspaces is that the CMake files will not have the correct file addresses. In this case, simply create a new platofrm and applications and then import the necessary .c and .h files into the directory
> of the relevant applications.
>
> *HOWEVER*, if you do create a new platform component, there is an issue with Vitis where, if a BRAM controller and peripheral are used in the hardware design, the bram drivers are not imported with the Board Support Package (BSP). In order to
> fix this, go to the platform in question and go `<Top of platform directory>->hw->sdt` and open `system-top.dts`. Next, scroll down to the section that says `address-map` and add in the line `<base address, &(name of controller), base address, memory size>`
> like shown [here](./Vitis/double_eth_100_tester/double_eth_100_pltfrm/hw/sdt/system-top.dts). The base address and other components can be found by looking at the `Memory Inspector` tab when working on a block diagram in Vivado. In the case of the linked
> example, the BRAM controller's name is `axi_bram_ctrl_0`, the base address is `0x40000000`, and the memory size is `0x2000` bytes.
>
> To make the changes to `system-top.dts` stay, following the steps in the [Vivado Installation Research Memo](./Documents/Research%20Memo%20-%20Installing%20and%20Using%20Vivado%20and%20Vitis.pdf) to refresh the BSP settings for **BOTH** the first-stage bootloader
> and the standalone processor. If done correctly, after recompiling of the BSP has finished, you should see a line in the output terminal saying that BRAM drivers were successfully added.

For base functionality, for the full communication loop the platform, `double_eth_and_spi_pltfrm`, `board_one_script`, and `board_two_script` must build without errors. For the Ethernet-only test, only `double_eth_100_pltfrm` and `double_eth_100_tester` need to be built without errors. If they do, the ZedBoards can be wired up and then programmed, which will be discussed in the next section.

>[!NOTE]
>There will always be at least one error in the main driver file for each project, as the line below always throws an error:
>```
>u8 bd_space[0x100000] __attribute__ ((aligned (0x100000)));
>```
>**THIS IS OKAY** and will build correctly. The Rx and Tx frames used in the scripts cannot be in cached memory, so algining a large chunk of space to use for them is important.

>[!CAUTION]
>In the [double_eth_spi](./Vitis/double_eth_spi) workspace there is an application project called `board_one_script_NEW`. This contains two additional files, `marvellphy.h` and `marvellphy_driver.c`, as well as slight modifications to the other files to utilize driver. These files were written to allow the PHY, which is the chip that implements the physical layer of the OSI model, to be configured instead of it being hard-coded to 100 Mbps Ethernet like it is currently in both the full communication loop and the Ethernet-only projects. However, something does not work with the project, causing execution to fail sometimes but succeed at others. I didn't have enough time to find the issue with this, but it is recommended that someone try to get it functional, as being able to configure the PHY to other speeds or modes may be necessary in the future based on how the synaptic module gets implemented.

# [STEP 3] Wiring and Programming

In order to actually use the code, the ZedBoards have to be linked together. Other than connecting them via an Ethernet cable and setting up serial terminals to get UART debugging lines while the code runs (the amount of debug statements can be controlled via the `verbose` definitions in the main header file (either `dual_spi_eth.h` or `dual_eth.h`)), there are a few things that need to be done to get the programs working.

First, make sure that the serial terminals (I personally use PuTTY) use 115200 baud, 8N1 communication. This is the default for the ZedBoards. Two different terminals will be needed, one that will connect to the first ZedBoard (henceforth referred to as 'Board 1') and one that will connect to the second ZedBoard (henceforth referred to as 'Board 2').

Second, the dipswitches on the ZedBoards will need to be set to make sure the local and destination MAC addresses are correctly set for the programs. Dipswitches 3-0 are used to set the least-significant nibble of the **LOCAL** MAC address and dipsitches 7-4 are used to set the least-significant nibble of the **DESTINATION** MAC address. To ensure that Board 1 and Board 2 can communicate, the positions of dipswitches 3-0 on Board 1 must be the same as dipswitches 7-4 on Board 2 and vice versa.

Third, the boards need to be wired. The wiring diagrams for the Ethernet-only program and the full communication loop, respectively, are shown below:

![The wiring diagram for the full communication loop](./Documents/double_eth_spi_schematic_schem.png)

![The wiring diagram for the Ethernet-only communication](./Documents/Ethernet%20Test%20Plan%20Schematic_schem.png)

After wiring the boards, each one will need programmed individually.
>[!CAUTION]
> Only plug in **ONE** board at a time when programming! Otherwise, errors will occur!

Outputs should now be able to be seen in the serial terminals. Simply follow the instructions printed and press the external button to start the test once both boards have finished their setup (which can be seen in the terminal). To exit the program, press the center button on each ZedBoard. If the Ethernet-only script functioned correctly, the values displayed during setup on Board 1 should be printed out at the end of the test on Board 2 and vice versa. For the full communication loop, the values displayed during setup on Board 2 should be seen on Board 1, and all zeros should be seen on Board 2 (as no data is getting saved to Board 2).

# Next Steps

The main next step for this repo will be to finish the aforementioned PHY driver and show that it works. The other next step can only take place once the synaptic module is implemented in Verilog, after which the synaptic module can be packaged as a custom IP in Vivado and hooked up to the full communication loop to replace the BRAM and SPI1, which uses the MIO pins on each board. By connecting the various SPI flag and SPI pins to the packaged synaptic module implementation, testing can be done to see if the synaptic module is able to correctly interface with the existing communication loop and send data between itself and another board's synaptic module.

# Various Notes

>[!WARNING]
> It is *REALLY* hard to make Vitis applications pick up hardware changes made to an .xsa file. In my experience, your best bet, upon making a hardware change, is going to be to make a new platform with the new .xsa file, make new application components using that platform, and then import any existing .h and .c files from applications using the old platform to them. Otherwise, it is really easy to think something is wrong with your code with it is just because a random change didn't carry over.
>
>This is something that will be necessary to do when changing the speed of Ethernet communication. It will have to be changed both on the hardware level, by modifying the ENET0 clock of the processing system by going to the Clocks tab when editing the settings of the processing system in a Vivado block diagram, and in software, by passing a different speed into the PHY driver functions, once they have been finished.

>[!NOTE]
> The PHY used is a Marvell 88E1518 PHY, the documentation for which can be found online. The same applies to the Ethernet and SPI modules on the ZedBoards, the drivers for which can be found [here](https://github.com/Xilinx/embeddedsw/blob/master/XilinxProcessorIPLib/drivers/) under the `xemacps` and `xspips` folders, respectively. The documentation in `xemacps.h` is particularly helpful. There are also various resources cited in the bibliography of our final report that could be useful, especially the videos by Bina Bhatt regarding how to make Ethernet work on ZedBoards.

>[!WARNING]
>When doing development with Gigabit Ethernet, it is important to make sure there is always at least one free TxBd at any given moment, as Xilinx has documented that frames can be double-sent if that is not the case (see the main driver files of the different projects, as well as the Known Issues page of the Ethernet section in the ZedBoard's Technical Reference Manual for more information).

>[!CAUTION]
>When using SPI0 in controller mode, which is what is needed for the full communication loop and will be needed once the synaptic module is ready for testing, the `SPI0_SS_I` pin **MUST** be grounded by using the constant IP and setting the value to 0. This prevents the module from thinking it is in multiple master mode, which can cause issues in functionality. This is talked about in the SPI section of the ZedBoard technical reference manual. 
