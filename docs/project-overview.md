# CDA-ToF project overview

The NUCLEO-C562RE reads the VL53L7CX on the X-NUCLEO-53L7A1 over I²C1 and sends 8×8 distance and status frames to a PC over USB. Acquisition starts at boot. Recording starts when an SDS host connects.

Use the on-board ST-Link USB connector for programming and debugging over SWD. Connect the MCU user USB port (CN13) to the PC for SDS data. The [README](../README.md) covers setup and capture. The [specification](../specification.md) describes the measurement and recording requirements.

## Project structure

| Path | Responsibility |
| --- | --- |
| [CDA-ToF.csolution.yml](../CDA-ToF.csolution.yml) | Selects the STM32C562RET6, Debug build, AC6 compiler, ST-Link debugger and pack versions. |
| [Application/CDA-ToF.cproject.yml](../Application/CDA-ToF.cproject.yml) | Selects components, source groups, include paths, sensor outputs and linker regions. |
| [Application/main.c](../Application/main.c) | Initialises RTX5 and starts the application threads. |
| [Application/sensor.c](../Application/sensor.c) and [platform.c](../Application/platform.c) | Configure continuous ranging and connect ST’s sensor driver to HAL2 I²C and RTX timing. |
| [Application/stream.c](../Application/stream.c) and [console.c](../Application/console.c) | Serialize measurements and manage SDS. Keep diagnostic text in RAM, separate from the stream. |
| [Application/Board](../Application/Board) | Initialise I²C1 at 100 kHz on PB6 (SCL) and PB7 (SDA). Adapt the STM32 USB full-speed peripheral to the CMSIS USB Device driver interface. |
| [Application/RTE](../Application/RTE) | Configure RTX5, SDS, MDK USB and the AC6 linker script. |
| [Board/CDA-ToF.ioc2](../Board/CDA-ToF.ioc2) and [Firmware](../Firmware) | Store the STM32CubeMX2 hardware configuration, HAL2 drivers and memory region definitions. |
| [Dependencies/x-cube-tof1](../Dependencies/x-cube-tof1) | ST’s VL53L7CX driver and sensor firmware. |
| [Dependencies/stm32c5xx_dfp](../Dependencies/stm32c5xx_dfp) | Local STM32C562 startup, system clock code, device headers and [ST licence](../Dependencies/stm32c5xx_dfp/LICENSE.md). |

### Device family pack

The project compiles `Source/startup_stm32c562xx.c` and `Source/Templates/system_stm32c5xx.c` from the local copy of `STMicroelectronics::stm32c5xx_dfp@2.2.0`. Its `Include` directory supplies `stm32c5xx.h`, `stm32c562xx.h` and `system_stm32c5xx.h`.

The solution still uses the installed DFP for device information and flash programming. CMSIS, RTX5, SDS and MDK-Middleware remain pack dependencies. When upgrading the DFP, review the five local files and licence together, update the origin comment in the project file and rebuild.

## Threads and data flow

After reset, the startup code calls `SystemInit()` and enters the C runtime. In `main()`, the application updates the core clock, initialises RTX5, creates a four-frame message queue and starts the scheduler with two application threads. RTX runs at 1,000 ticks per second, so each tick represents 1 ms.

| Application thread | Stack | Work |
| --- | ---: | --- |
| `Acquisition` | 4,096 bytes | Starts continuous 8×8 ranging at 10 Hz. Checks data readiness, reads each available frame and waits 5 ticks between polls. |
| `SDS transport` | 4,096 bytes | Retries SDS initialisation every 500 ticks on failure. Exchanges control flags, drains the queue and waits 100 ticks between exchanges. |

The SDS system thread and MDK USB workers handle the underlying I/O. Their settings are in [RTE/SDS](../Application/RTE/SDS) and [RTE/USB](../Application/RTE/USB).

The acquisition thread timestamps each completed frame before queuing it. It never waits for USB. When the host signals `ALIVE`, the transport thread requests `START` and opens the `ToF` stream. Losing the heartbeat closes the stream and clears the queue so the next recording starts with fresh measurements.

### Debugging with CDA

- If the sensor fails to start, inspect `acquisition_error`, `sensor_stage` and `sensor_error`. Stage 5 means ranging started. The thread keeps running after a startup failure but skips polling.
- Compare `scheduler_ticks` (loop iterations) with `sensor_frames` (successful reads). The sensor delivers about one frame every 100 ms, even though the thread polls more often.
- Check `stream_ready` and `stream_error` for host connectivity. `frames_sent` counts complete writes accepted by SDS. `frames_dropped` includes frames produced without a host, full-queue drops and incomplete writes. An increasing count before connection is expected.
- Inspect `diagnostic_text` and `diagnostic_count` for middleware messages. The buffer retains the last 512 characters.

## Outputs

The Debug build writes `CDA-ToF.axf` (ELF image with debug information) and `CDA-ToF.hex` (Intel HEX programming image) to `out/CDA-ToF/NUCLEO-C562RE/Debug/`.

[CDA-ToF.sdsio.yml](../CDA-ToF.sdsio.yml) directs the host to save `Recordings/ToF.<label>.sds`. Each record starts with two little-endian 32-bit values, the acquisition tick and the payload length. The following 192 bytes match [Metadata/ToF.sds.yml](../Metadata/ToF.sds.yml).

| Payload bytes | Field | Interpretation |
| --- | --- | --- |
| 0–127 | `distance_mm` | 8×8 signed 16-bit distances in millimetres, little-endian |
| 128–191 | `target_status` | 8×8 unsigned 8-bit status codes |

Both arrays use native zone index `row * 8 + column`. Check the status for the same zone before using its distance. Status 5 indicates a valid target. The driver uses the enabled target count to mark empty zones with 255. The count itself is omitted from the recording.

## Tools and verification

1. Open the solution in VS Code with Keil Studio and CMSIS Developer Assistant (CDA). [vcpkg-configuration.json](../vcpkg-configuration.json) pins CMSIS-Toolbox 2.16.0, Arm Compiler 6.24.0, CMake 4.4.0 and Ninja 1.13.2.
2. Use CDA to refresh the solution after project edits, build `CDA-ToF.Debug+NUCLEO-C562RE` and load the image through ST-Link. Run the target during capture.
3. Connect the Arm SDS extension to the SDSIO Monitor using the project configuration, or run [start-recording.ps1](../start-recording.ps1) from PowerShell to start SDSIO-Server. Use one host at a time.
4. From the repository root, check a saved capture with Python 3. Substitute the filename of the recording you want to inspect.

```powershell
python tools/check_recording.py Recordings/ToF.0.sds
```

The [checker](../tools/check_recording.py) verifies record boundaries, payload sizes and increasing timestamps. Its JSON report includes frame rate, interval range, distance range and status counts. A passing result confirms the recording structure. To check distance accuracy, compare valid zones against a target at a measured distance.

For hardware changes, use STM32CubeMX2 with the saved `.ioc2` file. [fix_pin_configuration.py](../tools/fix_pin_configuration.py) rewrites the saved I²C1 clock assignment to PB6 (Arduino D15). Review any regenerated board code before replacing the application’s I²C and USB setup.
