# CDA-ToF (work in progress)

This application is a **Time of Flight (ToF)** sensor interface that uses Synchronous Data Streaming (SDS) for validation.

It uses the ST [NUCLEO-C562RE](https://www.st.com/en/evaluation-tools/nucleo-c562re.html) evaluation board with an [X-NUCLEO-53L7A1](https://www.st.com/en/evaluation-tools/x-nucleo-53l7a1.html) expansion board mounted on top. The expansion board features an 8x8 multizone Time-of-Flight (ToF) ranging sensor.

![NUCLEO-C562RE board with ToF extension board](./NUCLEO-C562RE_ToF_extension.jpg)

The project was created with the [CMSIS Developer Assistant (CDA)](https://marketplace.visualstudio.com/items?itemName=Arm.cmsis-developer-assistant).
You can follow the same steps with other sensors and microcontrollers.

## Quick Start

Start using CDA in VS Code with these three easy steps:

1. Install [Keil Studio](https://marketplace.visualstudio.com/items?itemName=Arm.keil-studio-pack).
2. Install [CMSIS Developer Assistant](https://marketplace.visualstudio.com/items?itemName=Arm.cmsis-developer-assistant).
3. Open the [command palette](https://code.visualstudio.com/docs/getstarted/userinterface#_command-palette) and run
   **CMSIS Developer Assistant: Configure Agent**.
4. Connect the board to the PC with both USB interfaces. One is for the ST-Link debug adapter and the other one is the USB interface of the microcontroller, which is used for the SDS communication.

## Project Creation with CDA Prompts

When this example was created, there was not board support pack (BSP) for the NUCLEO-C562RE board, and the device family pack (DFP) did not include manuals. The prompts therefore supplied links to the manuals and included hints to guide project setup.

The project was created with CDA in three steps:

- [Specification](#specification). Define the hardware setup, CMSIS project configuration, and USB data stream for the sensor readings. Review the specification before implementation.
- [Implementation](#implement). Build the application from the approved specification and test it on the connected NUCLEO-C562RE board.
- [Review](#review). Improve code with comments, copy pack source files to the project, and create a project overview.

The following prompts were used to create this example:

### Specification

```txt
I have a STM32 NUCLEO-C562RE board with a STM32C562RE MCU connected to my PC. 
On its Arduino connector, a X-NUCLEO-53L7A1 expansion board is connected.
This 8x8 multizone ToF sensor is connected to the I2C interface of the MCU.
Capture distance and target status and validate it via SDS.

Create a new csolution project named CDA-ToF.
Use latest CMSIS packs and build tools available, download it from offical sources.
Use the on-board ST-Link for Flash download and debugging.
Use RTX5 and SDS via USB for capturing the sensor stream.

Before start implementing, create docs/specification.md file and let me review it.

Here related manuals, you may download these:
https://www.st.com/resource/en/user_manual/um3615-stm32c5-nucleo64-board-mb2213-stmicroelectronics.zip
https://www.st.com/resource/en/user_manual/um3067-getting-started-with-the-xnucleo53l7a1-expansion-board-for-stm32-nucleo-based-on-the-vl53l7cx-stmicroelectronics.pdf
https://www.st.com/resource/en/user_manual/um3038-a-guide-to-using-the-vl53l7cx-timeofflight-multizone-ranging-sensor-with-90-fov-stmicroelectronics.pdf
https://www.st.com/resource/en/product_presentation/x-nucleo-53l7a1-quick-start-guide.pdf
https://www.st.com/resource/en/datasheet/vl53l7cx.pdf

Use the CMSIS Developer Assistant in all stages.
Select compatible tool versions and pin them in vcpkg-configuration.json.
The STM32C5xx is supported by STM32CubeMX2 (installed on my computer), not by CubeMX.
 
For validation with SDS, create CDA-ToF.sdsio.yml and a separate stream metadata file that defines distance and target status as two 8 × 8 arrays.
```

### Implement

```txt
specification.md looks good. Start implementing and testing on the connected board.
```

### Review

```txt
Copy pack sources into the project and note origin as comment in project.
Add comments where they clarify the code.
Document the structure, threads, outputs, and tools in docs/project-overview.md.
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
