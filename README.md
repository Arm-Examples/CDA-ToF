# CDA-ToF (work in progress)
This is a *Time of Flight* Sensor (ToF) example application that uses Synchronous Data Streaming (SDS) and was created with the CMSIS Developer Assistant (CDA). It is designed for the ST [NUCLEO-C562RE](https://www.st.com/en/evaluation-tools/nucleo-c562re.html) evaluation board with an [X-NUCLEO-53L7A1](https://www.st.com/en/evaluation-tools/x-nucleo-53l7a1.html) expansion board mounted on top. The expansion board features an 8x8 multizone  Time-of-Flight (ToF) ranging sensor. The same approach can be used with other microcontrollers and sensors.


## Quick Start

Start using CDA in VS Code with these three easy steps:

1. Install [Keil Studio](https://marketplace.visualstudio.com/items?itemName=Arm.keil-studio-pack).
2. Install [CMSIS Developer Assistant](https://marketplace.visualstudio.com/items?itemName=Arm.cmsis-developer-assistant).
3. Open the [command palette](https://code.visualstudio.com/docs/getstarted/userinterface#_command-palette) and run
   **CMSIS Developer Assistant: Configure Agent**.
4. Connect the board to the PC with both USB interfaces. One is for the ST-Link debug adapter and the other one is the USB interface of the microcontroller, which is used for the SDS communication.
<img src="./NUCLEO-C562RE_ToF_extension.jpg" alt="NUCLEO-C562RE board with ToF extension board" width="600" height="341" align="left">

<br clear="left"/>

## Prompts

The following prompts were used to create this example:

### Project Creation

```txt
I have a STM32 NUCLEO-C562RE development board with a STM32C562RE MCU connected to my PC. 
On its Arduino UNO R3 connector, a X-NUCLEO-53L7A1 expansion board is connected with a 8x8 multizone ToF ranging sensor. 
This sensor is connected to the I2C interface of the microcontroller. 
Project requirements:
- Use the CMSIS Developer Assistant in all stages for this project, such as creating a project, generating code, building and debugging the application.
- Create a new CMSIS csolution project named CDA-ToF and use the newest mutually compatible CMSIS packs and build tools available in the installed environment or official package sources.
- Create a vcpkg-configuration.json file and pin the select tool versions there.
- This project should collect distance information of all 8x8 zones with the ToF sensor periodically and transmit the data via SDS to the host PC.
- Use CMSIS SDS with USB data transfer for the ToF data. The SDS data payload should only contain the 8x8 zones distance information, as well as the 8x8 zone status information.
- Acquire all 64 zones of the ToF sensor with 10 frames per second. Preserve the sensor’s native zone ordering. Record distance in millimetres as 64 signed 16-bit values and target status as 64 unsigned 8-bit values.
- Use RTX5 for application scheduling and delays. 
- Start acquisition automatically after boot. 
- Automatically begin recording when the SDS host is connected and ready to accept a stream, without requiring a separate manual Record command. Frames should be dropped, when the SDS host cannot keep up with the data rate (which usually should not happen).
- Create CDA-ToF.sdsio.yml for SDS host configuration and a separate stream metadata YAML file defining the distance and status fields as two 8×8 arrays.
- Use the on-board ST-Link for Flash download and debugging.
- Consider that the STM32C5xx is supported by STM32CubeMX2, not by STM32Cubemx. Discover the installed STM32CubeMX2 version beneath %LOCALAPPDATA%\STMicroelectronics.
- You may download required official dependencies into the workspace, generate and edit project files, build, flash, reset, and debug the connected target.

Here are device and board manuals:
https://www.st.com/resource/en/user_manual/um3615-stm32c5-nucleo64-board-mb2213-stmicroelectronics.zip
ToF extension board:
https://www.st.com/resource/en/user_manual/um3067-getting-started-with-the-xnucleo53l7a1-expansion-board-for-stm32-nucleo-based-on-the-vl53l7cx-stmicroelectronics.pdf
https://www.st.com/resource/en/user_manual/um3038-a-guide-to-using-the-vl53l7cx-timeofflight-multizone-ranging-sensor-with-90-fov-stmicroelectronics.pdf
https://www.st.com/resource/en/product_presentation/x-nucleo-53l7a1-quick-start-guide.pdf
https://www.st.com/resource/en/datasheet/vl53l7cx.pdf
 
Create an specification.md and let me review it.
```

### Implement

```txt
specification.md looks good. Start implementing and testing on the board which is connected.
```

### Project files

| File | Purpose |
| --- | --- |
| `CDA-ToF.csolution.yml` | Defines the device, CMSIS packs, compiler and build variants. |
| `CDA-ToF.cproject.yml` | Lists shared application sources and CMSIS components |
| `main.c` | Starts the RTX5 RTOS and the threads that collect the measurement data |
| `vcpkg-configuration.json` | Toolchain and CMSIS Toolbox dependencies used by the development environment. |

CMSIS Toolbox also creates build indexes, generated RTE headers, and build
output directories; these are not application source files.