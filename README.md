# CDA-ToF

This application is a **Time of Flight (ToF)** sensor interface that uses Synchronous Data Streaming (SDS) for validation.

It uses the ST [NUCLEO-C562RE](https://www.st.com/en/evaluation-tools/nucleo-c562re.html) evaluation board with an [X-NUCLEO-53L7A1](https://www.st.com/en/evaluation-tools/x-nucleo-53l7a1.html) expansion board mounted on top. The expansion board features an 8x8 multizone Time-of-Flight (ToF) ranging sensor.

![NUCLEO-C562RE board with ToF extension board](./NUCLEO-C562RE_ToF_extension.jpg)

The project was created with the [CMSIS Developer Assistant (CDA)](https://marketplace.visualstudio.com/items?itemName=Arm.cmsis-developer-assistant).
You can follow the similar steps with other sensors and microcontrollers.

This example demonstrates rapid prototyping with CDA, but the code needs review and integration work before production use.

## Quick Start

Start using CDA in VS Code with these steps:

1. Install [Keil Studio](https://marketplace.visualstudio.com/items?itemName=Arm.keil-studio-pack).
2. Install [CMSIS Developer Assistant](https://marketplace.visualstudio.com/items?itemName=Arm.cmsis-developer-assistant).
3. Open the [command palette](https://code.visualstudio.com/docs/getstarted/userinterface#_command-palette) and run
   **CMSIS Developer Assistant: Configure Agent**.
4. Connect the board to the PC with both USB interfaces. One is for the ST-Link debug adapter and the other one is the USB interface of the microcontroller, which is used for the SDS communication.

## Project Creation with CDA Prompts

When this example was created, there was no board support pack (BSP) for the NUCLEO-C562RE board, and the device family pack (DFP) did not include manuals. The prompts therefore supplied links to the manuals and included hints to guide project setup.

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
Use Arm Compiler 6 (AC6) to build the project.
Use latest CMSIS packs and build tools available, download it from offical sources.
Use the on-board ST-Link for Flash download and debugging.
Use RTX5 and SDS via USB for capturing the sensor stream.

Before start implementing, create docs/specification.md file and let me review it.

You may download ST manuals UM3615, UM3067 and UM3038, the X-NUCLEO-53L7A1 quick start guide
and the VL53L7CX datasheet.

Use the CMSIS Developer Assistant in all stages.
Select compatible tool versions and pin them in vcpkg-configuration.json.
The STM32C5xx is supported by STM32CubeMX2 (installed on my computer), not by CubeMX.

For validation with SDS, create CDA-ToF.sdsio.yml and a separate stream metadata file
that defines distance and target status as two 8 × 8 arrays.
```

**ST reference documents**

- [UM3615 – STM32C5 Nucleo-64 board (ZIP)](https://www.st.com/resource/en/user_manual/um3615-stm32c5-nucleo64-board-mb2213-stmicroelectronics.zip)
- [UM3067 – Getting started with the X-NUCLEO-53L7A1](https://www.st.com/resource/en/user_manual/um3067-getting-started-with-the-xnucleo53l7a1-expansion-board-for-stm32-nucleo-based-on-the-vl53l7cx-stmicroelectronics.pdf)
- [UM3038 – VL53L7CX ranging sensor user guide](https://www.st.com/resource/en/user_manual/um3038-a-guide-to-using-the-vl53l7cx-timeofflight-multizone-ranging-sensor-with-90-fov-stmicroelectronics.pdf)
- [X-NUCLEO-53L7A1 quick start guide](https://www.st.com/resource/en/product_presentation/x-nucleo-53l7a1-quick-start-guide.pdf)
- [VL53L7CX datasheet](https://www.st.com/resource/en/datasheet/vl53l7cx.pdf)

### Implement

```txt
specification.md looks good. Start implementing and testing on the connected board.
```

### Review

```txt
Copy DFP pack sources into the project and note origin as comment in project.
Add comments where they clarify the code.
Document the structure, threads, outputs, and tools in docs/project-overview.md.
```

### Top-level files generated

- [CDA-ToF.csolution.yml](./CDA-ToF.csolution.yml) defines the CMSIS solution, target board, compiler and packs.
- [specification.md](./specification.md) contains the generated project specification.
- [CDA-ToF.sdsio.yml](./CDA-ToF.sdsio.yml) configures USB recording and the ToF stream for SDSIO-Server.

## Validate ToF Sensor Data

The VL53L7CX divides its field of view into an 8×8 grid of 64 zones. The firmware reads the sensor at 10 frames per second and streams the measurements to the PC over USB. SDS records each frame with a timestamp and two 8×8 arrays.

| Field | Data per zone | Meaning |
| --- | --- | --- |
| `distance_mm` | Signed 16-bit integer | Distance to the target in millimetres |
| `target_status` | Unsigned 8-bit integer | Sensor code indicating the quality of the measurement |

The same row and column in both arrays refer to the same zone. For example, a distance of 500 with status 5 means the sensor detected a valid target 500 mm away. Always check the status before using a distance.

[ToF.sds.yml](./Metadata/ToF.sds.yml) defines the layout of the 192-byte payload for each frame.

### Capture SDS files in VS Code

1. Connect both USB cables and run the firmware on the board.
2. Select [**Arm SDS**](https://marketplace.visualstudio.com/items?itemName=Arm.cmsis-sds) in the VS Code Activity Bar. In **SDS Data**, choose **Open SDS Configuration** and select [CDA-ToF.sdsio.yml](./CDA-ToF.sdsio.yml).
3. Select **Connect SDSIO Monitor**. The firmware starts recording automatically.
4. Select **Stop**, then **Disconnect SDSIO Monitor**. Find the capture in `Recordings/ToF.<label>.sds`.

### Analyse captured SDS files with CDA

CDA can analyse the recorded `.sds` files, for example the `target_status`. Example prompt:

```txt
Analyse Recordings/ToF.*.sds using Metadata/ToF.sds.yml. Check frame sizes and timing.
For each recording, show the percentage of each target_status code and explain what it means.
```

In our second recording, nearly three quarters of the 8×8 grid appeared grey. Had we lost data over USB?
CDA found all 290 frames had 192-byte payloads and timestamps 98–103 ms apart.
In 63% of the zone readings, the sensor reported status 0, meaning it had no fresh measurement.

```txt
Why do so many zones report status 0 and none report 255? Check the VL53L7CX driver and
project settings. For zones reporting status 10, what distances do you see?
```

CDA traced the missing 255 code to a disabled target count in the [project settings](Application/CDA-ToF.cproject.yml).
Without that count, the driver could not flag zones with no detected target. [ST's manual](https://www.st.com/resource/en/user_manual/um3038-a-guide-to-using-the-vl53l7cx-timeofflight-multizone-ranging-sensor-with-90-fov-stmicroelectronics.pdf#page=14) explains that status 10 means a target reappeared after a missed detection.
Over 90% of those readings were at least 2 m away, suggesting weak returns from the background.

We re-enabled the target count and selected [continuous ranging](Application/sensor.c) to improve sensitivity at 8×8 and 10 Hz.
The firmware builds. Record the same scene under the same lighting, then use this prompt to test whether more zones give valid distances.

```txt
Compare Recordings/ToF.1.sds with the new recording. Show the change in the percentage of valid
readings (status 5) for each zone as an 8×8 grid. Report statuses 0 and 255 separately.
```
