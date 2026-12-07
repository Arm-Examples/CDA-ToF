# CDA-ToF specification

## Purpose and scope

CDA-ToF shall acquire distance and target-status information from all 64 zones of a VL53L7CX Time-of-Flight sensor and record it on a host PC using CMSIS Synchronous Data Streaming (SDS) over USB. This specification captures the approved project proposal and the implementation decisions established during board bring-up.

“Shall” denotes a requirement. Version numbers and measured results below describe the current implementation baseline, rather than a claim that those versions will remain the newest available.

## Hardware

| Item | Specification |
| --- | --- |
| Development board | ST NUCLEO-C562RE, MB2213 |
| Microcontroller | STM32C562RET6, Cortex-M33 |
| Expansion board | X-NUCLEO-53L7A1 mounted on the Arduino UNO R3 headers |
| Sensor | VL53L7CX, 8×8 multizone ranging |
| Sensor interface | I²C1: PB6/SCL and PB7/SDA, alternate function AF4 |
| Sensor control | PB0 power enable; PB4 LPn; PB3 I²C reset |
| Programming/debugging | On-board ST-Link over SWD |
| Data connection | MCU USB full-speed device through user USB-C connector CN13 |

The PC shall have separate USB connections to ST-Link and to the MCU user USB interface. Sensor data shall use the MCU USB connection. The implementation uses 100 kHz I²C and polls sensor data readiness.

## Development and dependency requirements

- The project shall be a CMSIS csolution named `CDA-ToF`.
- The CMSIS Developer Assistant shall be used throughout project creation, code-generation integration, build, flash download, reset, and debugging. Board access and build operations shall follow its supported workflows.
- Dependency selection shall use the newest mutually compatible versions available in the installed environment or official package sources at the time of selection. Compatibility shall be demonstrated by building and testing the application.
- Selected build-tool versions shall be pinned in `vcpkg-configuration.json`. Pack versions shall be explicit in the solution and retained in `CDA-ToF.cbuild-pack.yml`.
- STM32 hardware configuration shall use **STM32CubeMX2**, discovered beneath `%LOCALAPPDATA%\STMicroelectronics`. STM32CubeMX shall not be substituted for STM32C5 configuration.
- Official dependency sources and their licence notices shall be preserved.

### Current implementation baseline

| Dependency | Selected version |
| --- | --- |
| CMSIS-Toolbox | 2.16.0 |
| Arm Compiler | 6.24.0 |
| CMake | 4.4.0 |
| Ninja | 1.13.2 |
| ARM CMSIS | 6.4.0 |
| ARM CMSIS-RTX | 5.9.1 |
| ARM SDS | 3.1.0 |
| Keil MDK-Middleware | 8.4.0 |
| ST STM32C5 device family pack | 2.2.0 |
| ST STM32C5 HAL2 | 2.2.0 |
| STM32CubeMX2 | 1.2.0 |
| VL53L7CX ULD API | 2.0.0 |

The sensor driver was obtained from the official [X-CUBE-TOF1 repository](https://github.com/STMicroelectronics/x-cube-tof1), commit `c12709c3ac802d91dd2a215178f53cb94c024709`.

## Acquisition requirements

1. Acquisition shall start automatically after boot, independently of host availability.
2. The sensor shall be configured for all 64 zones, one target per zone, at a nominal **10 frames per second**.
3. Each completed measurement shall be read once. Data readiness shall determine when a frame is available; polling shall not duplicate a previously read measurement.
4. Zone ordering shall remain identical to the sensor driver's native sequence. Array element `[row][column]` shall correspond to native zone index `row * 8 + column`.
5. Distances shall be represented in millimetres as signed 16-bit values. Target statuses shall retain the driver's native unsigned 8-bit codes.
6. No application rotation, transposition, mirroring, filtering, invalid-distance substitution, or status remapping shall be applied.
7. Unused sensor outputs may be disabled to reduce I²C transfer time while retaining distance and target-status data.

The 10 Hz requirement specifies the sensor configuration. Observed timing is subject to sensor clock tolerance and readiness polling; the application is not a calibrated timing source.

## SDS stream contract

The application shall expose one recording stream named **`ToF`**. Each frame shall contain exactly **192 payload bytes**:

| Field | Type | Shape | Byte offset | Length |
| --- | --- | --- | ---: | ---: |
| `distance_mm` | Little-endian signed `int16_t` | 8×8 | 0 | 128 bytes |
| `target_status` | Unsigned `uint8_t` | 8×8 | 128 | 64 bytes |

Both arrays shall be serialized in increasing native zone index. Serialization shall exclude structure padding. No timestamps, sequence counters, diagnostic fields, or other application data shall be added to the payload.

Standard SDS framing, including its timeslot and block length, is outside the application payload. The implementation uses the acquisition-time RTX tick as the SDS timeslot, with a 1 kHz tick rate. Nominal application payload throughput is **1,920 bytes per second**, excluding protocol overhead.

`Metadata/ToF.sds.yml` shall describe the two arrays, their types, distance unit, and nominal sample frequency. `CDA-ToF.sdsio.yml` shall configure USB transport, stream discovery, metadata location, and recording output location.

## Host readiness and recording lifecycle

- USB enumeration alone shall not trigger recording. Firmware shall wait for the SDS host readiness indication.
- Once the host is ready, firmware shall automatically request streaming and open the `ToF` stream. A separate manual Record command shall not be required.
- Acquisition shall continue while no host is present. Frames that cannot be delivered shall be discarded.
- Loss of host readiness shall disable submission to the stream, close the stream, and discard queued frames. A subsequent host connection shall automatically open a new recording with current measurements.
- USB/SDS initialization failures caused by an unavailable connection shall be retried without blocking acquisition.
- Starting the provided host launcher shall be sufficient to begin recording when firmware and USB are ready. Automatic recording means the host Stop command is not a persistent acquisition pause.

The implementation uses the SDS `ALIVE` flag to detect readiness and sets `START` automatically. SDS control exchange runs every 100 ms to match the framework's heartbeat expectations.

## Scheduling, buffering, and diagnostics

RTX5 shall provide application scheduling and delays. Acquisition and transport shall execute in separate threads so USB operations cannot block sensor acquisition. Sensor wait operations shall use RTX delays, and HAL timeout accounting shall use the RTX tick.

Buffering shall be bounded. The current design uses a four-frame message queue and a 1,024-byte SDS stream buffer. Queue submission and SDS writes from the frame-submission path shall be nonblocking. Congestion shall cause complete-frame drops, preserving distance/status pairing and record integrity.

Diagnostic counters and middleware diagnostic text may be retained in RAM for debugger inspection, but shall not be included in the SDS payload. `frames_sent` counts frames accepted by the SDS buffer; it does not acknowledge durable host storage.

## Hardware integration and project structure

The application shall use ST's VL53L7CX ULD and STM32C5 HAL2. A CMSIS USB Device adapter shall connect HAL2 to the SDS USB middleware. The current adapter supports this application's full-speed, single-buffer control/bulk operation and handles HAL's deferred USB address assignment.

| Artifact | Purpose |
| --- | --- |
| `CDA-ToF.csolution.yml` | Active solution, device, packs, target, and debugger |
| `Application/CDA-ToF.cproject.yml` | Application sources and CMSIS components |
| `Application/main.c` | RTX startup and acquisition scheduling |
| `Application/sensor.c` | Sensor initialization, configuration, and acquisition |
| `Application/stream.c` | Serialization, buffering, readiness, and stream lifecycle |
| `Application/Board/` | Adapted board initialization and HAL2 USB adapter |
| `Board/CDA-ToF.ioc2` | Saved STM32CubeMX2 configuration |
| `Firmware/` | Exported vendor dependencies and reference generation output |
| `Dependencies/x-cube-tof1/` | Official sensor driver dependency |
| `vcpkg-configuration.json` | Pinned build tools |
| `CDA-ToF.cbuild-pack.yml` | Resolved pack versions |
| `CDA-ToF.sdsio.yml` | SDS host configuration |
| `Metadata/ToF.sds.yml` | Stream layout metadata |
| `start-recording.ps1` | Host recording launcher |
| `tools/check_recording.py` | Capture layout and timing validation |

The root solution is the application entry point. Regenerated board files shall be reviewed against the actual Arduino pin routing before replacing the adapted application files.

## Verification and acceptance

| Check | Acceptance criterion |
| --- | --- |
| Build | CMSIS Developer Assistant builds the selected target successfully with pinned dependencies |
| Flash/debug | On-board ST-Link programs the image and supports live application inspection |
| Boot | Acquisition starts without user input or a running SDS host |
| Sensor | All 64 distance and status elements are acquired with no sensor communication error in the test interval |
| Rate | Sensor is configured to 8×8 at 10 Hz; sustained capture timing is measured and reported |
| Ordering and layout | Code preserves native indices; every recorded payload decodes into exactly 64 signed distances followed by 64 unsigned statuses |
| Automatic recording | Starting a ready host opens a recording without a Record command |
| Backpressure | A temporarily stalled host causes complete-frame drops while acquisition continues; streaming recovers afterward |
| Reconnection | Stopping and restarting the host resumes recording automatically with current data |
| Resources | Image fits device flash/RAM and no RTX stack overflow is observed during bring-up |

### Recorded bring-up evidence

The existing [test report](TEST-RESULTS.txt) records successful build, flash/debug, sensor acquisition, automatic recording, host-process reconnection, and operation without a host. A 732-frame capture contained only 192-byte payloads over 73.640 seconds, averaging 9.9267 frames per second. An eight-second host stall produced 73 dropped frames while acquisition continued and recovered without a reported sensor error.

Reported image usage was 138,528 bytes of flash and 63,524 bytes of RAM. These are observations from the tested build, not fixed resource budgets for future changes.

Physical USB cable removal/reinsertion was not separately validated. Optical calibration, absolute ranging accuracy, all possible scenes, and long-duration endurance testing are outside the completed bring-up evidence.

## Reference documents

- ST UM3615: STM32C5 Nucleo-64 board, MB2213.
- ST UM3067: X-NUCLEO-53L7A1 expansion board.
- ST UM3038: VL53L7CX multizone ranging sensor guide.
- ST VL53L7CX datasheet and X-NUCLEO-53L7A1 quick-start guide.
- Documentation supplied with the selected CMSIS, RTX5, SDS, USB middleware, and ST dependency versions.
