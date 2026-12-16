**NXP Application Code Hub**

[<img src="https://mcuxpresso.nxp.com/static/icon/nxp-logo-color.svg" width="100"/>](https://www.nxp.com)

## Dual-Board CAN Communication with FlexCAN IP Driver (LLD)
This example shows how to use the FlexCAN IP driver (LLD, no AUTOSAR layers) on the FRDM-A-S32K118 to exchange CAN frames between two boards. The same firmware is flashed on both boards, with the role selected by the boardSender variable: one board sends a frame every 500 ms and the other receives it and signals it on the RGB LED. Status is reported on the LPUART console.

[<p align="center"><img src="images/FRDM-A-S32K118_CAN.png" width="500"/></p>](images/FRDM-A-S32K118_CAN.png)

#### Boards: FRDM-A-S32K118
#### Categories: Networking
#### Peripherals: CAN, GPIO, UART
#### Toolchains: S32 Design Studio IDE

## Table of Contents
1. [Software and Tools](#step1)
2. [Hardware](#step2)
3. [Setup](#step3)
4. [Results](#step4)
5. [Support](#step5)
6. [Release Notes](#step6)

## 1. Software and Tools<a name="step1"></a>

This example was developed using the FRDM Automotive Bundle for S32K1. To download and install the complete software and tools ecosystem, use the following link:
- [S32K1 FRDM Automotive Board Installation Package](https://www.nxp.com/app-autopackagemgr/automotive-software-package-manager:AUTO-SW-PACKAGE-MANAGER?currentTab=0&selectedDevices=S32K1&applicationVersionID=155)

## 2. Hardware<a name="step2"></a>

### 2.1 Required Hardware
- 2x [FRDM-A-S32K118](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-A-S32K118)<p><img src="images/FRDM-A-S32K118.png" width="600"><p>
- 2x USB Type-C cables (power supply and debug)
- 1x CAN bus cable (twisted-pair wire for CAN_H / CAN_L or DB9 connector cable)

### 2.2 Hardware Connection
- Connect each board to the PC with a USB cable for power and debug.
- Connect the CAN_H and CAN_L lines (and GND) between the two boards through the CAN bus J12 connectors:
  [<p><img src="images/FRDM-A-S32K118_CAN_Connections.png" width="600"/></p>](images/FRDM-A-S32K118_CAN_Connections.png)
## 3. Setup<a name="step3"></a>

### 3.1 Import the Project into S32 Design Studio IDE
1. Open S32 Design Studio IDE, in the Dashboard Panel, choose **Import project from Application Code Hub**.
[<p align="center"><img src="images/import_project_1.png" width="300"/></p>](./images/import_project_1.png)

2. Search for the demo by name. Open the project, click the **GitHub** link from this window;
   S32 Design Studio IDE will automatically retrieve project attributes, then click **Next>**.
[<p align="center"><img src="images/import_project_3.png" width="600"/></p>](./images/import_project_3.png)

3. Select the **main** branch and click **Next>**.
4. Choose your local path in **Destination -> Directory** and click **Next>**.
5. Select **Import existing Eclipse projects** then click **Next>**.
6. Select the project and click **Finish**.

### 3.2 Generating, Building and Running the Example
1. In Project Explorer, right-click the project and select **Update Code and Build Project**.
   This generates the RTD configuration (Pins, Clocks, Peripherals) and builds the project.
   Make sure the build completes and the `*.elf` is generated without errors.
[<p align="center"><img src="images/update_and_build.png" width="250"/></p>](./images/update_and_build.png)
   Press **Yes** in the **SDK Component Management** pop-up window to continue.

2. Go to **Debug -> Debug Configurations**. A configuration is provided for this project:

        Configuration Name                  Description
        -------------------------------     -----------------------
        $(example)_debug_flash_pemicro      Debug the FLASH configuration using PEmicro probe

   Select the configuration and click **Debug** to start the debug session.
   Use the toolbar controls to run, pause, or step through the program.

3. Open a serial terminal (e.g. Tera Term or PuTTY) on the COM port of each board:
   - Baud rate: **115200**
   - Data bits: 8, Parity: None, Stop bits: 1, Flow control: None

4. Click **Resume (F8)** on both boards. The same `.elf` is used on both boards.

### 3.3 How to Use
Both boards run the same code. The role is selected in `src/main.c` with the `boardSender` variable:

| boardSender | Role     | Behavior                                                        |
|:-----------:|:--------:|-----------------------------------------------------------------|
| TRUE        | SENDER   | Sends a CAN frame (ID 0x100, 8 bytes) every 500 ms              |
| FALSE       | RECEIVER | Receives frames and flashes the green LED for each frame        |

Build and flash the project twice: once with `boardSender = TRUE` on board A, once with `boardSender = FALSE` on board B.

### 3.4 Software Structure

| File                | Description                                                        |
|:-------------------:|--------------------------------------------------------------------|
| `src/main.c`        | System init, role selection, 500 ms send loop / receive handling   |
| `src/can_app.c/h`   | Thin wrapper over `FlexCAN_Ip_*`: init, send, Rx/Tx/error callbacks, UART output |

The FlexCAN driver is configured in the Peripherals tool (`FRDM_A_S32K118_Can_LLD.mex`):
FLEXCAN_0, normal mode, 500 kbit/s, Rx interrupt on MB0 (accepts any ID), Tx polling on MB1, `FlexCAN_UserCallback` and `FlexCAN_ErrorCallback` as callbacks.

## 4. Results<a name="step4"></a>

### 4.1 UART Console Output (115200, 8N1)

Sender:

```
[INIT] Board role: SENDER
[CAN TX] Sending ID=0x100 len=8 ...
[CAN TX] OK - frame confirmed
```

Receiver:

```
[INIT] Board role: RECEIVER
[CAN RX] ID=0x100 len=8 data: 00 02 03 04 05 06 07 08
```

The first payload byte is a rolling counter incremented on every frame.

### 4.2 RGB LED Behavior

| LED   | Meaning                                         |
|:-----:|-------------------------------------------------|
| BLUE  | On while a frame is being sent                  |
| GREEN | On (receiver) when a frame has been received    |
| RED   | Bus-Off, or no acknowledge / TX timeout         |

### 4.3 Diagnostic Variables

| Variable            | Description                               |
|:-------------------:|-------------------------------------------|
| `App_bNewRxFrame`   | Set by the Rx callback, cleared by main   |
| `App_RxCanId`       | ID of the last received frame             |
| `App_RxData[8]`     | Payload of the last received frame        |

## 5. Support<a name="step5"></a>
For general technical questions related to NXP microcontrollers, please use the *NXP Community Forum*.
#### Project Metadata

<!----- Boards ----->
[![Board badge](https://img.shields.io/badge/Board-FRDM&ndash;A&ndash;S32K118-blue)](https://mcuxpresso.nxp.com/appcodehub?hwBoard=FRDM-A-S32K118)

<!----- Categories ----->
[![Category badge](https://img.shields.io/badge/Category-NETWORKING-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=networking)

<!----- Peripherals ----->
[![Peripheral badge](https://img.shields.io/badge/Peripheral-CAN-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=can)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-GPIO-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=gpio)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-UART-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=uart)

<!----- Toolchains ----->
[![Toolchain badge](https://img.shields.io/badge/Toolchain-S32%20DESIGN%20STUDIO%20IDE-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=s32_design_studio_ide)

Questions regarding the content/correctness of this example can be entered as Issues within this GitHub repository.

>**Note**: For more general technical questions regarding NXP Microcontrollers and the difference in expected functionality, enter your questions on the [NXP Community Forum](https://community.nxp.com/)

[![Follow us on Youtube](https://img.shields.io/badge/Youtube-Follow%20us%20on%20Youtube-red.svg)](https://www.youtube.com/NXP_Semiconductors)
[![Follow us on LinkedIn](https://img.shields.io/badge/LinkedIn-Follow%20us%20on%20LinkedIn-blue.svg)](https://www.linkedin.com/company/nxp-semiconductors)
[![Follow us on Facebook](https://img.shields.io/badge/Facebook-Follow%20us%20on%20Facebook-blue.svg)](https://www.facebook.com/nxpsemi/)
[![Follow us on Twitter](https://img.shields.io/badge/X-Follow%20us%20on%20X-black.svg)](https://x.com/NXP)

## 6. Release Notes<a name="step6"></a>
| Version | Description / Update                           | Date                          |
|:-------:|------------------------------------------------|------------------------------:|
| 1.0     | Initial release on Application Code Hub        | December 17<sup>th</sup> 2026 |
