# Firmware Overview

Choose the example that matches the data or detection behavior you need. The names in the
**ModusToolbox IDE** column are the application names shown in the Eclipse-based IDE. The
**GitHub repository / Project Creator app ID** column gives the repository name to find on
GitHub and the value to use with Project Creator's `--app-id` option.

![](images/tools/mtb_ide_fw_overview.png)

| What you want to do | ModusToolbox IDE application name | GitHub repository / Project Creator app ID |
|:--|:--|:--|
| Read raw **ADC samples** for your own processing | `XENSIV_60GHz_CMOS_Radar_FIFO_Read_ADC_Data` | [mtb-example-psoc6-cmos-radar-fifo-read](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-fifo-read) |
| Use on-chip motion and **presence detection** with a generic **battery- or wired-device configuration** | `XENSIV_60GHz_CMOS_Radar_Motion_Detection` | [mtb-example-psoc6-cmos-radar-motion-detection](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-motion-detection) |
| **Stream** intermediate on-chip motion-detection **data like range FFT** for advanced processing or another application | `XENSIV_60GHz_CMOS_Radar_OnChip_Motion_Detection_Data_Streaming_CSK` | [mtb-example-psoc6-cmos-radar-on-chip-md-data-streaming-csk](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-on-chip-md-data-streaming-csk) |
| Detect **motion and static targets** indoors with high-performance **clutter suppression (wired devices)** | `XENSIV_60GHz_CMOS_Radar_Presence_Detection_and_Localization` | [mtb-example-psoc6-cmos-radar-clutter-clustering](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-clutter-clustering) |
| Use **clutter-suppressed presence detection** in a **battery-powered device**, including sensor power cycling | `XENSIV_60GHz_CMOS_Radar_Presence_Detection_and_Localization_Power_Cycle` | [mtb-example-psoc6-cmos-radar-clutter-clustering-power-cycle](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-clutter-clustering-power-cycle) |
| Detect and **track people** in an indoor **wired-device setup** without on-chip processing | `XENSIV_60GHz_CMOS_Radar_Presence_Detection_and_Tracking` | [mtb-example-psoc6-cmos-radar-people-tracking](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-people-tracking) |

> **Note:** Check each repository's README for its supported hardware, setup, and detailed behavior before building or using an example.
