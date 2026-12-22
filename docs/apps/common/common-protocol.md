# Host interface (protocol) description

This protocol is meant for UART connections.

## UART hardware configuration

The pre-configured UART configuration can be found in the table below:

| Parameter       | Value     |
| --------------- | --------- |
| Baudrate [baud] | 2.000.000 |
| Data bits       | 8         |
| Parity          | None      |
| Stop bits       | 1         |
| Flow control    | None      |

The host does not need flow control. On the CSK, the firmware uses hardware flow control (CTS, P5_7) on the link
between the PSOC&trade; 6 and the KitProg3 USB-UART bridge. Without it, KitProg3 drops blocks of bytes when its
buffer overruns at high load. Build with `UART_HW_FLOW_CONTROL=0` to disable it.
When no host has the port open, KitProg3 holds CTS and output stops. The CSK firmware keeps processing: after
100 ms without transmit progress it drops whole output lines until the host reads again. Dropped lines are counted
in `capabilities.uart.tx_lines_dropped` (see command 1).

## Frame format

The protocol uses a binary input protocol for commands (data) sent from the host to the embedded device.
Any data (events, messages and acknowledgments) from embedded device to the host is sent as text formatted as JSON.

Each command that is requested from the host is acknowledged by the embedded device.

```mermaid
sequenceDiagram
    participant Host as Host
    participant Device as Embedded device
    Host->>+Device: Sent command (see Input)
    Device-->>-Host: Acknowledge command with status<br> (see Output "Acknowledge")
```

### Input

The structure of a binary command is shown in following diagram.

![Input protocol format](./images/protocol/input_protocol_format.png)

- **Header** is a fixed byte 0xD9
- **Command ID** specifies the command that is sent through the payload
- **Length** is a 16-bit unsigned payload size in little-endian byte order
- **Checksum** is the CRC16 of Header + Command ID + Length + Payload, in CRC-16/CCITT-FALSE format

```c
/* The function will return a 16-bit checksum (in little endian) for the input array. */
uint16_t crc16(uint8_t *src_data, uint32_t src_data_len) {
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < src_data_len; i++) {
        crc = ((uint8_t)(crc >> 8) | (crc << 8)) ^ src_data[i];
        crc ^= (uint8_t)(crc & 0xFF) >> 4;
        crc ^= (crc << 12);
        crc ^= ((crc & 0xFF) << 5);
    }
    return (crc);
}
```

<a id="commands-reference"></a>

### Commands

The _Command ID_ field of the input protocol indicates what is sent as payload within the frame.

### Terminology

- **algo_configuration:** Low-level algorithm configuration.
- **algo_user_configuration:** High-level user-facing configuration derived from or mapped to low-level configuration.
- **algo_user_configuration_schema:** Metadata schema for `algo_user_configuration`, used by GUI tooling to generate user-friendly controls on-the-fly. In protocol payloads this is exposed as `user_configuration_schema`.

| Legacy term | Protocol/FW term | JSON field/key in protocol |
| ----------- | ---------------- | -------------------------- |
| configuration | algo_configuration | `configuration` (backward-compatible key) |
| settings | algo_user_configuration | `settings` (backward-compatible key) |
| ifx_usecase_settings_schema_json | algo_user_configuration_schema | `user_configuration_schema` |

### Firmware names used in this document

Command and event availability is described with the two CSK firmware names:

- **PDT Firmware** (`presence_detection_and_tracking`): reads raw ADC data from the radar sensor and feeds a pre-compiled radar algorithm. Code examples `presence-detection-tracking/mtb` (CSK), `presence-detection-tracking/armino/bk7236` and `presence-detection-tracking/artery/at32f403a` (AT32F403A).
- **Evaluation Firmware** (`evaluation_on_chip`): configures the radar sensor for on-chip motion detection and reports the detected targets, or streams raw ADC data. It contains no radar algorithm. Development repository only: `apps/evaluation-fw/csk`.

The other code examples implement the `get_info` command only (command `1`).

### Command/implementation alignment summary

| Command ID | Name in protocol | Name in implementation | Availability |
| ---------- | ---------------- | ---------------------- | ------------ |
| 0 | Reserved | `TERMINAL_CMD_TYPE_EMPTY` | All firmware |
| 1 | Get info | `TERMINAL_CMD_TYPE_GET_INFO` (`TERMINAL_CMD_TYPE_GET_VERSION` legacy alias) | All firmware |
| 2 | Set algo_configuration | `TERMINAL_CMD_TYPE_APPLY_CONFIGURATION` | PDT Firmware |
| 3 | Apply algo_user_configuration | `TERMINAL_CMD_TYPE_APPLY_ALGO_USER_CONFIGURATION` | PDT Firmware |
| 4 | Switch source | `TERMINAL_CMD_TYPE_SWITCH_SOURCE` | PDT Firmware, Evaluation Firmware |
| 5 | Process frame | `TERMINAL_CMD_TYPE_PROCESS_FRAME` | PDT Firmware |
| 6 | Get algo_configuration | `TERMINAL_CMD_TYPE_GET_CONFIGURATION` | PDT Firmware |
| 7 | Get algo_user_configuration | `TERMINAL_CMD_TYPE_GET_ALGO_USER_CONFIGURATION` | PDT Firmware |
| 8 | Get register list | `TERMINAL_CMD_TYPE_GET_REGISTER_LIST` | PDT Firmware, Evaluation Firmware |
| 9 | Set register list | `TERMINAL_CMD_TYPE_SET_REGISTER_LIST` | Evaluation Firmware |
| 10 | Set frame stream | `TERMINAL_CMD_TYPE_SET_FRAME_STREAM` | PDT Firmware |

### Command 0: Reserved

- **Purpose:** Placeholder for invalid/empty command.
- **Payload:** None.
- **Acknowledge:** `{"cmd": { "id": 0, "state": 0 }}`
- **Rationale:** Keeping `0` reserved avoids accidental execution when buffers are uninitialized.

### Command 1: Get info (legacy alias: Get version)

- **Purpose:** Query host-visible firmware, algorithm, and sensor metadata.
- **Payload:** None (`length = 0`).
- **Output:** JSONL info packet followed by command acknowledge.

The response always includes the following fields:

```json
{
  "version": "<fw-version>",
  "name": "<fw-name>",
  "build": "<git-hash>",
  "cpu_freq": "<cpu-frequency-hz>",
  "cpu": "<cpu-type>",
  "event_info": {
    "detection_type_mapping": { "<int-key>": "<label>" }
  },
  "sensor_info": {
    "driver_version": "<sensor-driver-version>",
    "name": "<sensor-name>",
    "is_configurable": "<true|false>",
    "xtal_mhz": "<float>"
  }
}
```

**`event_info`** provides metadata for interpreting unsolicited events emitted by the firmware:
- `detection_type_mapping`: maps integer detection type values (as string keys) found in `detections` events to human-readable labels.
- `types` (Evaluation Firmware only): maps unsolicited event field names to their format hint (e.g., `"zones"` for zone-array fields such as `azimuth_clutter` and `elevation_clutter`).

**Conditional extension (PDT Firmware):** the response also includes `algo_info`:

```json
{
  "algo_info": {
    "version": "<usecase-semver>",
    "name": "<usecase-name>",
    "is_configurable": true,
    "user_configuration_schema": { "...": "..." }
  }
}
```

**Conditional extension (PDT Firmware):** the response also includes `capabilities`, which lists the supported command IDs and describes the radar frame used by the frame stream ([command 10](#command-10-set-frame-stream)) and by [command 5](#command-5-process-frame):

```json
{
  "capabilities": {
    "commands": [1, 2, 3, 4, 5, 6, 7, 8, 10],
    "frame_stream": { "content_type": "application/x-radar-frame", "every_n": 0, "skipped": 0 },
    "radar_frame": { "bytes": 6528, "dtype": "uint16", "chirps": 17, "samples": 64, "rx": 3, "layout": "fifo" },
    "uart": { "tx_lines_dropped": 0 }
  }
}
```

- `frame_stream.every_n`: current stream setting (`0` = off).
- `frame_stream.skipped`: frames of the current or last stream that were not sent because the UART transmit buffer was full. Reset when a stream is started, kept after it is stopped, so the host can read it after a recording.
- `radar_frame`: size and shape of one raw frame. `layout: "fifo"` means the samples are in sensor FIFO order, i.e. the same buffer the algorithm receives.
- `uart.tx_lines_dropped` (CSK only): output lines dropped since boot because the UART transmit stalled, for example when no host was reading. Not reset.
- Host tools should check `commands` before using command `8` or `10` and treat a missing `capabilities` key as "neither available".

**Example: PDT Firmware (off-chip, MCU-based algorithm)**

```json
{
    "algo_info": {
        "is_configurable": true,
        "name": "common",
        "user_configuration_schema": {
            "description": "Configuration settings for presence detection and tracking use case",
            "entries": {
                "fov": {
                    "description": "Field of view configuration for detection area",
                    "entries": {
                        "angle_deg": {
                            "description": "Azimuth angle settings in degrees",
                            "entries": {
                                "max": {
                                    "default": 90,
                                    "description": "Maximum azimuth angle in degrees (field of view)",
                                    "max": 90.0,
                                    "min": -90.0,
                                    "step": 1.0,
                                    "title": "Maximum Azimuth Angle",
                                    "type": "float"
                                },
                                "min": {
                                    "default": -90,
                                    "description": "Minimum azimuth angle in degrees (field of view)",
                                    "max": 90.0,
                                    "min": -90.0,
                                    "step": 1.0,
                                    "title": "Minimum Azimuth Angle",
                                    "type": "float"
                                }
                            },
                            "title": "Azimuth Angle",
                            "type": "group"
                        },
                        "range_m": {
                            "description": "Range settings in meters",
                            "entries": {
                                "max": {
                                    "default": 10,
                                    "description": "Maximum detection range in meters",
                                    "max": 20.0,
                                    "min": 0.0,
                                    "step": 0.001,
                                    "title": "Maximum Range",
                                    "type": "float"
                                },
                                "min": {
                                    "default": 0,
                                    "description": "Minimum detection range in meters",
                                    "max": 20.0,
                                    "min": 0.0,
                                    "step": 0.001,
                                    "title": "Minimum Range",
                                    "type": "float"
                                }
                            },
                            "title": "Range",
                            "type": "group"
                        }
                    },
                    "title": "Field of View",
                    "type": "group"
                },
                "sensor_mounting": {
                    "description": "Radar sensor mounting and orientation configuration",
                    "entries": {
                        "mounting_height_m": {
                            "default": 1.5,
                            "description": "Radar mounting height above ground in meters",
                            "max": 5.0,
                            "min": 0.5,
                            "step": 0.1,
                            "title": "Mounting Height",
                            "type": "float"
                        },
                        "orientation_tx": {
                            "default": 0,
                            "description": "Transmit antenna orientation configuration",
                            "enumeration": {
                                "BottomLeft": 1,
                                "BottomRight": 3,
                                "TopLeft": 0,
                                "TopRight": 2
                            },
                            "title": "TX Antenna Orientation",
                            "type": "enum"
                        },
                        "tilt_angle_deg": {
                            "default": 0,
                            "description": "Radar tilt angle in degrees (positive is downward)",
                            "max": 45.0,
                            "min": -45.0,
                            "step": 0.5,
                            "title": "Tilt Angle",
                            "type": "float"
                        }
                    },
                    "title": "Sensor Mounting",
                    "type": "group"
                }
            },
            "title": "Presence Detection and Tracking Use-Case Settings",
            "type": "group"
        },
        "version": "1.0.0-40fae62+common.indoorSmartar17"
    },
    "build": "2b86ce9",
    "cpu": "Cortex-M4",
    "cpu_freq": 150000000,
    "event_info": {
        "detection_type_mapping": {
            "1": "CW Macro",
            "2": "CW Micro",
            "3": "CW Static"
        }
    },
    "name": "presence_detection_and_tracking",
    "sensor_info": {
        "driver_version": "0.5.12",
        "is_configurable": false,
        "name": "BGT60CUTR13AIP",
        "xtal_mhz": 80.0
    },
    "version": "1.1.1.dev7+g2b86ce9.d20260409"
}
```

**Example: Evaluation Firmware (on-chip, radar sensor motion detection)**

```json
{
    "build": "2b86ce9",
    "cpu": "Cortex-M4",
    "cpu_freq": 150000000,
    "event_info": {
        "types": {
            "azimuth_clutter": "zones",
            "elevation_clutter": "zones"
        },
        "detection_type_mapping": {
            "1": "ULP",
            "2": "RD",
            "3": "ULP Clustered"
        }
    },
    "name": "evaluation_on_chip",
    "sensor_info": {
        "driver_version": "0.5.12",
        "is_configurable": false,
        "name": "BGT60CUTR13AIP",
        "xtal_mhz": 80.0
    },
    "version": "1.1.1.dev7+g2b86ce9.d20260409"
}
```

- **Rationale:** The GUI uses this packet for capability discovery and dynamic UI setup. `event_info` enables interpretation of emitted events without hard-coded host-side knowledge. The `user_configuration_schema` extension (PDT Firmware) enables schema-driven forms/legends.

### Command 2: Set algo_configuration

- **Purpose:** Apply full `algo_configuration` and reinitialize the use-case.
- **Payload:** `algo_configuration` JSON string, null-terminated (`'\0'`).
- **Output:** Message (`info`/`warning`) and acknowledge.
- **Availability:** PDT Firmware.
- **Rationale:** Configuration may change radar pipeline fundamentals; full reinit keeps runtime state consistent.

### Command 3: Apply algo_user_configuration

- **Purpose:** Apply runtime `algo_user_configuration` on top of current `algo_configuration`.
- **Payload:** `algo_user_configuration` JSON string, null-terminated (`'\0'`).
- **Output:** Message (`"Applied user_configuration."` or parse warning) and acknowledge.
- **Availability:** PDT Firmware.
- **Rationale:** Separating `algo_user_configuration` from full `algo_configuration` allows low-disruption tuning from host/GUI.

### Command 4: Switch source

- **Purpose:** Select radar live input or host-provided frame input.
- **Payload:** 1 byte.
  - `0x00`: Radar input
  - `0x01`: Terminal input
- **Output:** Debug/warning message and acknowledge.
- **Effect:** The use-case is re-initialized (algorithm state cleared, configuration kept) with the next processed frame, live or from [command 5](#command-5-process-frame). Switching to terminal input and replaying the same frames therefore gives the same events every time, and switching to radar input starts a live run from the same state as a replay.
- **Example output (switch to terminal):**

```
{"debug": "Input source changes to terminal."}
{"cmd": {"id": 4, "state": 1}}
```

- **Example output (switch to radar):**

```
{"debug": "Input source changes to radar."}
{"cmd": {"id": 4, "state": 1}}
```

- **Rationale:** A single-byte selector minimizes latency and lets tools switch quickly between live mode and replay mode.

### Command 5: Process frame

- **Purpose:** Submit one radar frame from host when source is terminal.
- **Payload:** One raw radar frame of 16-bit samples (`uint16_t[]`, little-endian) in the layout reported by `capabilities.radar_frame` of [command 1](#command-1-get-info-legacy-alias-get-version). The payload length must equal `capabilities.radar_frame.bytes`; otherwise the frame is rejected with a warning and `state = 0`. Frames recorded with [command 10](#command-10-set-frame-stream) can be sent unchanged.
- **Output:** Event JSONL (depending on algorithm result) and acknowledge. The first frame after switching the source resets the use-case.
- **Availability:** PDT Firmware.
- **Example output (no detection):**

```
{"ts": "00:00:01.045", "elapsed_ms": 45, "frames_dropped": 0, "presence": false, "tracks": {}}
{"cmd": {"id": 5, "state": 1}}
```

- **Example output (presence with track):**

```
{"ts": "00:00:05.703", "elapsed_ms": 45, "frames_dropped": 0, "presence": true, "tracks": {"t1": {"range": 5.7, "azimuth": -32.4}}}
{"cmd": {"id": 5, "state": 1}}
```

- **Rationale:** Explicit frame injection supports deterministic replay and offline debugging.

### Command 6: Get algo_configuration

- **Purpose:** Read current full `algo_configuration`.
- **Payload:** None (`length = 0`).
- **Output:**

```json
{"configuration": { "key0": "value0", "...": "..." }}
```

- **Availability:** PDT Firmware.
- **Rationale:** Host tools can show complete active `algo_configuration` and export snapshots.

### Command 7: Get algo_user_configuration

- **Purpose:** Read current `algo_user_configuration`.
- **Payload:** None (`length = 0`).
- **Output:**

```json
{"settings": { "key0": "value0", "...": "..." }}
```

- **Availability:** PDT Firmware.
- **Rationale:** Host tools can synchronize runtime controls with embedded `algo_user_configuration`.

### Command 8: Get register list

- **Purpose:** Read current radar register list plus motion-detection metadata.
- **Payload:** None (`length = 0`).
- **Output (shape):**

```json
{
  "register_list": [
    { "address": "0x0000", "value": "0x00000000" }
  ],
  "meta": {
    "ulp": { "enabled": true, "range_resolution_m": 0.0, "velocity_grid_mps": [] },
    "rd": { "enabled": true, "range_resolution_m": 0.0, "velocity_grid_mps": [] },
    "enable_clustering": false,
    "enable_clutter_detection": false
  }
}
```

- **Availability:** Evaluation Firmware, PDT Firmware.
- **PDT Firmware:** returns the register list compiled into the firmware (the one the sensor is configured with) as one line, without `meta`. The list is read-only (there is no command 9). With the default configuration the line is about 25 KB (about 0.13 s at 2 Mbaud), so calling it during a frame stream delays the next frames. Advertised in `capabilities.commands` of [command 1](#command-1-get-info-legacy-alias-get-version). Host tools use it to store the sensor configuration with a recording.
- **Rationale:** Register and meta values are bundled to keep low-level sensor state and algorithm mode synchronized in one transaction.

### Command 9: Set register list

- **Purpose:** Apply radar register list and optional metadata.
- **Payload:** JSON object with `register_list` and optional `meta`.
- **Input payload example (shape):**

```json
{
  "register_list": [
    { "address": "0x0000", "value": "0x00000000" }
  ],
  "meta": {
    "ulp": { "enabled": true, "range_resolution_m": 0.0, "velocity_grid_mps": [] },
    "rd": { "enabled": true, "range_resolution_m": 0.0, "velocity_grid_mps": [] },
    "calib": {
      "calibration_address_rx0": 0.0,
      "calibration_address_rx1": 0.0,
      "calibration_address_rx2": 0.0
    },
    "enable_clustering": false,
    "enable_clutter_detection": false
  }
}
```

- **Availability:** Evaluation Firmware.
- **Rationale:** Structured JSON allows host applications to atomically configure hardware registers and matching algorithm metadata.

### Command 10: Set frame stream

- **Purpose:** Stream live radar frames to the host, e.g. to record them and replay them later with [command 5](#command-5-process-frame).
- **Payload:** 1 byte `N`.
  - `0x00`: Off (default after boot).
  - `N > 0`: Stream every N-th processed live radar frame.
- **Output:** Acknowledge. While enabled, each streamed frame is sent as a [radar frame data event](#radar-frame-data-events) right after the algorithm event of the same frame.
- **Availability:** PDT Firmware on CSK, BK7236 and AT32F403A; see `capabilities` in [command 1](#command-1-get-info-legacy-alias-get-version).
- **Bandwidth:** One frame line is about 8.8 kB (base64). The firmware sends UART output by DMA, so streaming does not slow down processing. Frame lines are best effort: a frame line that does not fit into the transmit buffer is skipped and counted in `capabilities.frame_stream.skipped`; algorithm events and acknowledges are never skipped. Frames injected with command 5 are never streamed.
  - CSK at 2 Mbaud (about 200 kB/s): `N = 1` (about 180 kB/s at 20 frames/s).
  - BK7236 at 2 Mbaud (default): `N = 1`. At 921600 baud (about 92 kB/s) use `N >= 2`; `N = 2` uses nearly the whole link.
  - AT32F403A at 2 Mbaud (default): `N = 1`. At 921600 baud use `N >= 2`.
  - The BK7236 and AT32F403A application UARTs have no flow control, so the host's USB-UART adapter can lose bytes at this load (about 0.5% of frame lines with an FT232R). Hosts must discard lines that are not valid JSON or whose `content` does not decode to `capabilities.radar_frame.bytes`.
- **Rationale:** Frames are sent over the production UART, so recording needs no debugger (RTT). The data event format is the `ifxalgoapi` data event, so recordings can be used by host algorithm tools directly.

## Output

The output uses text formatted as JSONL format. Each input command is acknowledged.

### Acknowledge input command

These messages are used to acknowledge an input command.

```
{"cmd": { "id": <Command ID>, "state": <State> }}
```

- **Command ID** See input [commands section](#commands)
- **State**: Integer value which indicates that the command was either _processed = 1_ else _0_. In case of _0_ a warning message is expected to inform the user of the application.

### Compatibility and migration notes

- Command `1` should be referred to as **Get info**. **Get version** is a legacy alias kept for backward compatibility in code.
- Command IDs `8` and `9` are valid only for the Evaluation Firmware.
- Protocol naming uses `algo_configuration`, `algo_user_configuration`, and `user_configuration_schema` (concept: `algo_user_configuration_schema`).
- Downloaded algorithm binaries/libraries may still expose legacy naming (`configuration`, `settings`, `ifx_usecase_settings_schema_json`); keep those names unchanged there.
- Host code should ignore unknown top-level keys in JSON output so protocol extensions remain backward-compatible.

### Unsolicited events and messages

These messages may be sent at any time from the embedded device.

**Events**

The event format depends on the firmware. The `ts` field type also differs: the PDT Firmware uses a time string (`"HH:MM:SS.mmm"`), while the Evaluation Firmware uses a frame counter (`uint32`).

**PDT Firmware — presence and tracking events**

Events include _presence_, _tracking_, and _zoning_ information.

```
{"ts": "00:00:00.000", "elapsed_ms": 45, "frames_dropped": 0, "presence": false, "tracks": {}}
{"ts": "00:05:45.703", "elapsed_ms": 45, "frames_dropped": 0, "presence": true, "tracks": {"t1": {"range": 5.7, "azimuth": -32.4}}}
{"ts": "00:05:46.870", "elapsed_ms": 45, "frames_dropped": 0, "presence": true, "tracks": {"t1": {"range": 5.7, "azimuth": -32.3}}}
{"ts": "00:05:47.538", "elapsed_ms": 45, "frames_dropped": 0, "presence": true, "tracks": {"t1": {"range": 5.7, "azimuth": -32.3}, "t2": {"range": 16.1, "azimuth": 51.8}}}
{"ts": "00:05:47.571", "elapsed_ms": 45, "frames_dropped": 0, "presence": true, "tracks": {"t1": {"range": 5.7, "azimuth": -32.3}, "t2": {"range": 16.3, "azimuth": 51.7}}}
{"ts": "00:05:48.321", "elapsed_ms": 45, "frames_dropped": 0, "presence": true, "tracks": {}}
{"ts": "00:05:55.431", "elapsed_ms": 45, "frames_dropped": 0, "presence": false, "tracks": {}}
{"ts": "00:06:30.125"}
```

<a id="radar-frame-data-events"></a>**PDT Firmware — radar frame data events**

Sent only while the frame stream is enabled ([command 10](#command-10-set-frame-stream)). Each line follows the `ifxalgoapi` data event format and has the same `ts` as the algorithm event of that frame, so frames and events can be paired. `content` is the base64-encoded raw frame described by `capabilities.radar_frame`.

```
{"ts":"00:00:21.081","tracks":{...},"detections":{...},"elapsed_ms":20,"frames_dropped":1}
{"ts":"00:00:21.081","data":{"content_type":"application/x-radar-frame","content":"<base64, 6528 bytes decoded>"}}
```

**Evaluation Firmware — motion detection events**

Presence state:

```
{"ts": 1000, "presence": {"state": false}}
{"ts": 1001, "presence": {"state": true}}
```

Motion detections. The `type` field in each `data` row maps to `event_info.detection_type_mapping` (e.g., `1` → `"ULP"`, `2` → `"RD"`):

```
{"ts": 1002, "detections": {"attributes": ["range_m", "azimuth_deg", "elevation_deg", "magnitude_dBFS", "speed_mps", "rx_idx", "range_bin", "doppler_bin", "sequence_num", "type", "seq_count_1", "seq_count_2", "ir_stat"], "data": []}}
{"ts": 1003, "detections": {"attributes": ["range_m", "azimuth_deg", "elevation_deg", "magnitude_dBFS", "speed_mps", "rx_idx", "range_bin", "doppler_bin", "sequence_num", "type", "seq_count_1", "seq_count_2", "ir_stat"], "data": [[2.50, 15.30, 0.00, -42.10, 0.25, 1, 5, 2, 3, 1, 10, 0, 0]]}}
```

Clutter zone events (emitted when exclusion-zone registers are written; field names match `event_info.types`):

```
{"ts": 1010, "azimuth_clutter": {"active": [[2, 3], [4, 5]]}}
{"ts": 1011, "elevation_clutter": {"active": []}}
```

**Messages**

Messages come with a severity to inform the user of the application.

```
{"debug": "I am a debug message"}
{"info": "I am an informative message"}
{"warning": "I am a warning message"}
{"error": "I am an error message"}
```
