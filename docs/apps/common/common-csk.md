# Connected Sensor Kit (CSK)

<details><summary><b>Table of contents</b></summary>

- [Connected Sensor Kit (CSK)](#connected-sensor-kit-csk)
  - [Platform specifics](#platform-specifics)
  - [Hardware setup](#hardware-setup)
  - [Related resources](#related-resources)
  - [Other resources](#other-resources)

</details>

## Platform specifics

The platform name is **Connected Sensor Kit (CSK)** and is identified in the [MTB Project Creator](./common-mtb.md#create-the-project) by board ID **CYSBSYSKIT-DEV-01**. Common firmware-facing features are:

- SPI clock (MCU <-> radar sensor): 18.75 MHz
- The FW sends text-based message via UART to the host (i.e., exposed as virtual COM port):
  - Most examples use **2,000,000** baud, 8 data bits, no parity, and 1 stop bit (8N1)
  - UART startup delays are example-specific. Some firmware waits five seconds before initializing the UART (so that host can connect in time); refer to the individual example README for its startup behavior.
- Firmware sends host-facing status and responses as newline-delimited JSON. See [Common JSON Protocol](./common-protocol.md); supported commands and message fields depend on the example.

## Hardware setup

The code examples require the XENSIV&trade; BGT60CUTR13AIP radar wing board as part of the CSK.

1. Make sure all the jumper on  the CSK wing board are correctly set as shown in the image below.

   ![Radar wing board](./images/csk/csk_wing.jpg)

   **Figure 1. Radar wing board**

2. Connect the CSK wing board to the CYSBSYSKIT-DEV-01 kit through the pin headers and then connect the kit to the PC with the USB cable.

   ![Rapid IoT Connect Developer Kit](./images/csk/csk_evl_kit.jpg)

   **Figure 2. Rapid IoT Connect Developer Kit**

3. Place the CYSBSYSKIT-DEV-01 kit at a fixed location (for example, the corner of a room) to ensure optimal performance of the presence detection application

4. Ensure that the horizontal orientation of the radar wing board is on E-plane, which is indicated on the PCB of the radar wing board close to the antenna array with an "E" marking

## Related resources

Resources | Links
---------- | ----------------------------------
Application notes | [AN228571](https://www.infineon.com/AN228571) – Getting started with PSOC&trade; 6 MCU on ModusToolbox&trade; <br>  [AN215656](https://www.infineon.com/AN215656) – PSOC&trade; 6 MCU: Dual-CPU system design <br> [AN79953](https://www.infineon.com/AN79953) – Getting started with PSOC&trade; 4 MCU <br>  [AN85951](https://www.infineon.com/AN85951) – PSOC&trade; 4 and PSOC&trade; 6 MCU CAPSENSE&trade; design guide
Code examples | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 6 MCU datasheets](https://documentation.infineon.com/html/psoc6/bnm1651211483724.html) <br> [PSOC&trade; 6 technical reference manuals](https://documentation.infineon.com/html/psoc6/zrs1651212645947.html)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat1](https://github.com/Infineon/mtb-pdl-cat1) – PSOC&trade; 6 Peripheral Driver Library (PDL)  <br> [mtb-hal-cat1](https://github.com/Infineon/mtb-hal-cat1) – Hardware Abstraction Layer (HAL) library <br> [retarget-io](https://github.com/Infineon/retarget-io) – Utility library to retarget STDIO messages to a UART port <br>  [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL) <br>  [mtb-hal-cat2](https://github.com/Infineon/mtb-hal-cat2) – Hardware Abstraction Layer (HAL) library
Middleware on GitHub | [sensor-xensiv-bgt60cutrxx](https://github.com/Infineon/sensor-xensiv-bgt60cutrxx) – Driver library for Xensiv CMOS radar sensor and documents <br> [psoc6-middleware](https://github.com/Infineon/modustoolbox-software#psoc-6-middleware-libraries) – Links to all PSOC&trade; 6 MCU middleware
Tools | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development
Tools | [XENSIV&trade; CMOS Radar Visualization Tool](https://softwaretools.infineon.com/assets/com.ifx.tb.tool.xensivcmosradarvisualizationtool) – The XENSIV™ CMOS Radar Visualization Tool enables the configuration of the XENSIV™ BGT60CUTR13AIP 60GHz CMOS Radar sensor and visualization, recording and playback of detected target data from on-chip motion detector as well as Presence Detection and Tracking solution.

## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.

For more information about the connected sensor kit, see [IoT Sensors Platform](https://www.infineon.com/connectedsensorkit).