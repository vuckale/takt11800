# takt11800 - Compaq MX 11800 QMK/VIA Replacement PCB
![Default Layout](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/overview.jpg "Overview")

Sponsored by PCBWay - [Read More](#pcbway)

This project is a **drop-in replacement PCB** designed for the **Compaq MX 11800**, also known as the **Cherry G80-11800** a classic mechanical keyboard featuring **Cherry MX Brown switches** and an integrated **trackball**

Originally designed for use in server rooms and rack-mounted setups

### Project Features

- **Powered by QMK Firmware**
- **VIAL Support**
- **Trackball Support**
- **Drop-In Compatible**
- **USB-C Connectivity**

### Known Issues

During testing, the integrated trackball worked reliably with some MX 11800 variants (based on testing with a single German layout unit), but showed intermittent or unreliable behavior on others (such as international-layout versions). In some cases, the trackball would work inconsistently or fail to initialize.

At the time of writing, no reliable software solution has been found. Based on the observed behavior and the available hardware information, it is suspected that this may be related to a voltage level mismatch. The MCU operates at 3.3 V logic, while the original trackball assembly may expect 5 V logic levels. This has not yet been conclusively confirmed and remains under investigation.

A revised PCB is planned to address this potential issue at the hardware level. Until then, builders should be aware that trackball functionality may vary depending on the specific keyboard and trackball assembly used.

### BOM and CPL Orientation

The included BOM (Bill of Materials) and CPL (Component Placement List) are provided for orientation purposes. Depending on the assembly options selected and any variations in components, you may need to adjust these files when placing your order to ensure correct assembly

# Layout

## Default Layout
![Default Layout](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/default_layout.jpg "Default Layout")

This PCB supports multiple layout options. The previous image shows the default layout with colored keys and marked unit sizes that support alternate layouts. The default layout represents the configuration the keyboard is most commonly found in: ANSI enter with a 2.25u enter key, stepped caps lock, and a winkeyless 7u bottom row.

## Extended Layout
![Extended Layout](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/extended_layout.jpg "Extended Layout")

The extended layout adds support for additional four bottom row variations, which are marked on the image with the letters b–e. For easier assembly, these are also labeled on the PCB itself, with unit sizes marked next to the switch holes and a–e marked on the stabilizer holes. Additionally, the extended layout supports a non-stepped caps lock key, ISO enter, split left shift and a backspace and 2u shift that can be split into two 1u keys. The numpad can also be converted into a full 1u macropad

## PCB Overview
![Top View](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/3d_pcb_front.jpg "Top View")
![Back View](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/3d_pcb_back.jpg "Back View")
![MCU View](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/3d_mcu.jpg "MCU View")
![PS/2 Interface View](https://github.com/vuckale/takt11800/blob/master/Docs/jpgs/3d_ps2_interface.jpg "PS/2 Interface View")

## PCBWay

![PCBWAY PCB Showcase](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_pcb_showcase.JPEG)

### Ordering Process

The prototype PCB was manufactured by PCBWay. All files required to fabricate the board are available in the Fabrication Folder of this repository

![PCBWAY initial ui](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_init_ui.png)

The PCB was ordered from PCBWay by uploading the Gerber files as a .zip archive. The ordering interface automatically populated most manufacturing parameters with default values suitable for a standard 2-layer PCB. The only parameter I initially changed was the solder mask color to black for aesthetic reasons.

Other configurable manufacturing parameters include panelization, layer count, base material, PCB thickness, minimum track width and spacing, and copper weight. Solder mask color, silkscreen printing, surface finish, and via treatment can also be specified.

Additional options include custom FR-4 Tg ratings, castellated holes, edge plating, impedance control, and removal of the manufacturer's product number.

![PCBWAY solder mask color](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_solder_mask.png)

Full turnkey assembly was selected for this project, with all required components sourced and assembled by the PCBWay. Alternative assembly methods include fully or partially customer-supplied components.

Configurable assembly parameters include individual or panelized boards, top-side, bottom-side or double-sided assembly, and the allowance of substitute components.

During the ordering process, the assembly option was enabled and the corresponding parameters were entered as shown below:

![PCBWAY assembly checkbox](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_assembly.png)

After clicking "Save to Cart," you can upload the BOM, CPL, and component placement orientation files to complete your order.

![PCBWAY Upload bom, cpl, and component placement orientation](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_upload_bom_cpl_1.png)

![PCBWAY Upload bom, cpl, and component placement orientation](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_upload_bom_cpl_2.png)

After placing the order, design details could be clarified directly with PCBWay's engineering team, and errors in the Gerber files could be corrected before production

Before final assembly and shipping, the PCBs could be visually inspected and approved using high-resolution photographs provided by PCBWay

The production status could be monitored through PCBWay's online order tracking system, covering file review, fabrication, solder mask application, silkscreen printing, assembly, testing, and packaging

The total turnaround time was approximately two weeks, including PCB fabrication, component sourcing, and assembly. Each board arrived individually sealed in an anti-static bag, with additional protective wrapping and cushioning to prevent damage during transportation

![PCBWAY package](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_anti_static.JPEG)

![PCBWAY MCU and other components](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_mcu_overview.JPEG)

![PCBWAY solder mask and silk screen](https://github.com/vuckale/takt11800/blob/master/Docs/pcbway/pcbway_silkscreen_overview.JPEG)

### Assembly

The STM32 microcontroller contains a factory-programmed bootloader. With the board connected to the PC, bootloader mode can be entered by holding the BOOT switch, briefly pressing NRST, and then releasing BOOT.

The build uses a total of 105 switches. The standard ISO configuration requires six 2u stabilizers and one 7u stabilizer. The number and dimensions of the stabilizers may vary depending on the selected layout.

## License

This project is licensed under the **CERN Open Hardware Licence Version 2 - Strongly Reciprocal (CERN-OHL-S)**.

You are free to use, study, modify, and distribute the design files and products based on them, as long as any distributed modifications or derivative works are also released under the same license.

For the full license text, see the [LICENSE](LICENSE) file in this repository or visit the [official CERN OHL v2 page](https://gitlab.com/ohwr/project/cernohl/-/wikis/uploads/b236492596cfc91c12def7d50bbf7da0/cern_ohl_s_v2.pdf).

(C) 2025 [Aleksandar Vuckovic]
