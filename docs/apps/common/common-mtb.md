# ModusToolbox (MTB) Setup Instructions

This guide collects ModusToolbox setup instructions shared by all radar firmware code examples. Each example's README remains authoritative for its supported evaluation board, firmware configuration, algorithm behavior, output format, and host data path.

<details><summary><b>Table of contents</b></summary>

- [ModusToolbox (MTB) Setup Instructions](#modustoolbox-mtb-setup-instructions)
  - [Software requirements](#software-requirements)
    - [ModusToolbox™ (MTB)](#modustoolbox-mtb)
      - [Supported toolchains (make variable 'TOOLCHAIN')](#supported-toolchains-make-variable-toolchain)
    - [Terminal emulator](#terminal-emulator)
    - [Optional software](#optional-software)
  - [Using the code example](#using-the-code-example)
    - [Create the project](#create-the-project)
    - [Open the project](#open-the-project)
    - [Compile and flash the project using Eclipse IDE](#compile-and-flash-the-project-using-eclipse-ide)
    - [Debugging](#debugging)

<!-- \endcond -->

</details>

## Software requirements

### ModusToolbox&trade; (MTB)

1. Download ModusToolbox&trade; from the [Infineon Developer Center](https://www.infineon.com/design-resources/development-tools/sdk/modustoolbox-software).
2. Follow the [official installation guide](https://www.infineon.com/ModusToolboxInstallguide) (which contains pictures of each step) for the installation.

All code examples require:
- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.4 or later (recommended 3.9)
- Board support package (BSP) minimum required version: 5.0.0
- Programming language: C
- Associated parts: All [PSOC&trade; 6 MCU](https://www.infineon.com/cms/en/product/microcontroller/32-bit-psoc-arm-cortex-microcontroller/psoc-6-32-bit-arm-cortex-m4-mcu) parts

#### Supported toolchains (make variable 'TOOLCHAIN')

> **Note:** The preferred toolchain is selected via the make variable 'TOOLCHAIN'

| Toolchain | Tested Version | `TOOLCHAIN` value |
|:----|:----|:----|
| GNU Arm&reg; | 11.3.1 | `GCC_ARM` |
| Arm&reg; Compiler | 6.22 | `ARM` |
| IAR C/C++ Compiler | 9.50.2 | `IAR` |

`GCC_ARM` is the default value for `TOOLCHAIN`.

### Terminal emulator

Install a terminal emulator if you do not have one since the code examples will send data via the UART interface.
- Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).
- Other popular terminal emulators include Putty, RealTerm, and CoolTerm.
- Default UART settings of the code examples: baud rate = 2,000,000, data bits: 8, stop bits: 1, parity: none

![](./images/tools/app_init_in_terraterm.png)

### Optional software

This example requires no additional software or tools. However, for radar data visualization and analysis, you can use the XENSIV&trade; CMOS Radar Visualization Tool. This visualization tool can connect to the firmware via a COM port and can display the radar data (like detection events with range, angle and speed information) in real-time. For further information, please visit the website: https://softwaretools.infineon.com/assets/com.ifx.tb.tool.xensivcmosradarvisualizationtool

![](./images/tools/xensiv_radar_cmos_visualization_tool.png)

## Using the code example

### Create the project

ModusToolbox&trade; comes with the Project Creator tool. This tool downloads the Board Support Package (BSP) for your selected hardware board and also downloads the actual code example from GitHub. The BSP and the code example is usually provided as C code.

The "Project Creator" tool comes as GUI tool and a command line tool. The official [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) uses screenshots to guide trough the process, but here a short summary:

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by the code example.

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

   ![](./images/tools/mtb_project_creator_01_bsp_selection.png)

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box (select the name which is mentioned in the concrete code example `README`)

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

      ![](./images/tools/mtb_project_creator_02_app_selection.png)

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>

<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[Motion Detection](https://github.com/Infineon/mtb-example-psoc6-cmos-radar-motion-detection)" application with the desired name "my-motion-detection" configured for the ** BSP into the specified working directory, *./mtb_projects*:

   ```bash
   mkdir "C:/mtb_projects"
   project-creator-cli --board-id CYSBSYSKIT-DEV-01 --app-id mtb-example-psoc6-cmos-radar-motion-detection --user-app-name my-motion-detection --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
--------- | ------------- | -----------
`--board-id` | Defined in the \<id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id` | Select the name which is mentioned in the concrete code example `README` | Required
`--target-dir` | Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name` | Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf).

</details>

### Open the project

After the project has been created, you can open it in your preferred development environment.

<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

![](./images/tools/mtb_project_creator_03_open_in_eclipse.png)

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>

<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>

<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>

<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>

<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>

### Compile and flash the project using Eclipse IDE

After opening the project in Eclipse IDE, the IDE allows you to build, flash and debug the code example:

![](./images/tools/mtb_project_creator_03_open_in_eclipse.png)

> **Note:** Please connect the evaluation board before flashing!

After programming, the firmware starts automatically. All code examples output detections via the UART interface. Open a terminal application on the host to see the firmware output:

![](./images/tools/app_init_in_terraterm.png)

### Debugging

You can debug the example to step through the code.

<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

> **Note:** **(Only while debugging)** On the CM4 CPU, some code in `main()` may execute before the debugger halts at the beginning of `main()`. This means that some code executes twice – once before the debugger stops execution, and again after the debugger resets the program counter to the beginning of `main()`. See [PSOC&trade; 6 MCU: Code in main() executes before the debugger halts at the first line of main()](https://community.infineon.com/docs/DOC-21143) to learn about this and for the workaround.

</details>

<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>
