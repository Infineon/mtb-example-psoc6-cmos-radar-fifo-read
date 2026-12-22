# Presence Detection and Tracking (PDT) Algorithm Configuration

The PDT algorithm adapts to the installation through its user settings: sensor mounting, field of view, angle
correction and tracker. The [algorithm configuration reference](./pdt-algo/index.md#configuration) describes each
setting and its range. This page describes how to change the settings on a PDT firmware and how to correct angle
errors. Each example's documentation covers
the platform-specific parts: where to make settings permanent and which calibration the firmware ships with.

## Configure with the XENSIV&trade; CMOS Radar Visualization Tool

Connect the [XENSIV&trade; CMOS Radar Visualization Tool](https://softwaretools.infineon.com/assets/com.ifx.tb.tool.xensivcmosradarvisualizationtool)
to the firmware and open the **Algo Configuration** panel. **Apply** sends the settings to the connected firmware,
**Export** saves the complete algorithm configuration as JSON, and **Import** loads a saved configuration.

## Apply settings at runtime

The firmware accepts the algorithm configuration through the terminal commands of the
[Common JSON Protocol](./common-protocol.md):

| Command | Purpose |
| --- | --- |
| [3](./common-protocol.md#command-3-apply-algo_user_configuration) | Apply user settings. The payload may contain only the fields to change; omitted fields keep their current values. |
| [7](./common-protocol.md#command-7-get-algo_user_configuration) | Read the active user settings. |
| [2](./common-protocol.md#command-2-set-algo_configuration) | Apply a complete algorithm configuration, for example a file exported by the Visualization Tool. The algorithm is re-initialized. |
| [6](./common-protocol.md#command-6-get-algo_configuration) | Read the complete algorithm configuration. |

Example payload for command 3:

```json
{"sensor_mounting": {"tilt_angle_deg": -10}}
```

Runtime changes are held in RAM and are lost when the firmware resets.

## Make settings permanent

To keep settings across resets, set them in the firmware and rebuild it. The
[Use-Case API settings](./pdt-algo/api.md#settings) read and write the user settings in C. Each example's documentation
describes where its firmware initializes the algorithm configuration.

## Correcting angle errors

Two settings correct the reported angles, at different stages of the algorithm:

- The **calibration matrix** corrects the receiver phases of the hardware before the angles are calculated. It belongs
  to one sensor assembly (board, housing, cover) and is measured on a turntable.
- **Angle correction** is a user setting that corrects the reported azimuth of each detection afterwards. It
  compensates a remaining systematic azimuth error of an installation.

Before changing either, check that the mounting settings (`orientation_tx`, height and tilt) match the installation.

### Measure the angle error

1. Disable angle correction and set the azimuth field of view to at least −70° to +70°.
2. Let a person stand still at true azimuths from −70° to +70° in 10° steps, at 2 m, 4 m and 6 m.
3. At each position, note the azimuth of the person's detections in the firmware output or the Visualization Tool.
4. Plot the reported azimuth against the true azimuth for each distance.

Interpret the result:

| Result | Cause | Action |
| --- | --- | --- |
| The error has the same shape at all distances and is large, or the angles at 0° are already off | The calibration matrix does not match the sensor assembly | Use a calibration matrix for this assembly, see [Calibration matrix](#calibration-matrix) |
| The error changes with the distance | Mounting settings or reflections near the sensor | Check height, tilt and orientation; check the surroundings of the sensor |
| A small, consistent error remains with the correct calibration matrix | Installation-specific bias, for example from a cover | Use angle correction, see [Angle correction](#angle-correction) |

### Angle correction

Enter the measured azimuths in the angle correction settings: for each node from −70° to +70°, the azimuth the sensor
reported when the person stood at that angle, then enable the correction. Use the average over the distances. Nodes left
at their default value apply no correction. In the Visualization Tool, the values are in the **Angle Correction** group
of the Algo Configuration panel; with command 3 they are, for example:

```json
{"angle_correction": {"enable": true, "measured_deg": {"measured_at_m70": -64.0, "measured_at_p70": 66.5}}}
```

The [algorithm configuration reference](./pdt-algo/index.md#angle-correction) describes all angle correction settings,
including the handling of azimuths beyond ±70°. Make the values permanent like any other setting, see
[Make settings permanent](#make-settings-permanent).

### Calibration matrix

Calibration is specific to the sensor assembly. Each example's documentation identifies its shipped matrix and where the
firmware sets it; do not copy matrix values between assemblies. A new matrix is measured on a turntable over the field
of view; contact Infineon support to obtain one for your assembly.

A calibration consists of four members of the algorithm configuration: `calib_mat` (one 3×3 complex matrix each for
the E- and H-plane), `calib_mat_type` (Partial or Full) and the reference receivers `calib_ref_rx_h` and
`calib_ref_rx_e`. Always set all four together. The algorithm reference's
[calibration matrix update](./pdt-algo/wrapper.md#calibration-matrix-update) describes them.

To test a matrix without rebuilding, read the complete configuration with
[command 6](./common-protocol.md#command-6-get-algo_configuration), replace the four members in the JSON and send it
back with [command 2](./common-protocol.md#command-2-set-algo_configuration). In the JSON, each matrix is written row by
row: `"E": {"real": [[E11, E12, E13], [E21, E22, E23], [E31, E32, E33]], "imag": [...]}`. The change is lost at
reset; to make it permanent, follow the example's documentation.

The calibration matrix registers of the radar sensor (`MD_CAL_MAT_*` in the register list) are not used by the PDT
algorithm.
