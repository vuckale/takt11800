# Takt11800 for VIA

Use the VIA firmware with the [VIA v3 keyboard definition](takt11800.json).
The Vial build is separate.

## Flash the keyboard

Back up any remaps first. Hold **Esc** while plugging in the keyboard to
enter STM32 DFU. This resets saved settings. Release Esc and flash
`vuckale_takt11800_via.bin` with QMK Toolbox or run the following command
from the QMK root.

```sh
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D vuckale_takt11800_via.bin
```

## Load the keyboard definition

1. Open [VIA](https://usevia.app/) in Chrome or Edge.
2. In **Settings**, enable **Show Design tab**.
3. In **Design**, leave **Use V2 definitions** off and load
   `keyboards/vuckale/takt11800/keymaps/via/takt11800.json`.
4. Open **Configure** and authorize **Takt11800** if prompted.
5. In **Layouts**, select the PCB's bottom row (A–E) and any installed split
   keys or ISO Enter. The default is ANSI with bottom row A (7u spacebar).

The keyboard has two remappable layers. The isolated key to the right of
the navigation cluster toggles layer 1, which starts transparent.

The numpad + and Enter keys use a width of 0.99999u so VIA's 3D renderer
scales a standard keycap to 2u tall. At exactly 1u wide, VIA looks for
vertical models unavailable for these rows and displays 1u squares.
The 1.00001u gaps keep the split alternatives aligned.

## Rebuild

From the root of this QMK checkout, run
`qmk compile -kb vuckale/takt11800 -km via`.
