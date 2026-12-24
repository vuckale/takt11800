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

## Adjust the trackball

Open **Configure → Trackball → Sensitivity** to adjust the trackball.
Changes take effect immediately. Give VIA a moment to save them before
unplugging the keyboard.

- **Pointer speed** multiplies cursor travel on both axes from 1× to 10×.
  The default is 2×. Pointer speed does not affect scrolling.
- **Horizontal scroll speed** and **Vertical scroll speed** range from 1
  (slowest) to 20 (fastest). Both default to 2, one step right of the minimum.
- **Reverse left/right scrolling** and **Reverse up/down scrolling** swap
  the directions independently. Both switches start off.
- **Restore trackball defaults** sets pointer speed to 2× and both scroll
  speeds to 2. It turns off both direction switches and restores the button
  settings below. After saving, the keyboard asks VIA to refresh only the
  controls that changed. Keyboard mappings, macros and layout
  options stay intact.

## Remap the two trackball buttons

Open **Configure → Trackball → Buttons**. The first three controls assign
actions to the physical switches, independently of the keyboard layers.

| Gesture | Default action |
| --- | --- |
| Press left | Left click, or drag if you roll the ball |
| Press right and release without rolling | Right click |
| Hold right and roll | Scroll horizontally or vertically, without a right click |
| Press left and right together | Middle click |

Use the key pickers for mouse buttons 1–8, basic keys, modifiers, modified
keys such as Ctrl+C, or media keys. Layer actions, macros and tap-hold
keycodes are unsupported. Choose `KC_NO` for **Left + right together** to
disable the combined action and remove the wait for the second button.

Press both switches within 55 ms, before moving the ball, for the combined
action. Release both before starting another click. Movement starts a drag
or scroll immediately. If you change a mapping while pressing a button,
the new assignment applies after both buttons are released.

**Hold and roll to scroll** selects the physical left button, right button
or **Off**. The selected button sends its assigned action only on release
without movement. To drag or hold a modifier with that button, select the
other button or **Off**. You can also hold a keyboard key mapped to
**Mouse Button 3** and roll the ball to scroll.

## Rebuild

From the root of this QMK checkout, run
`qmk compile -kb vuckale/takt11800 -km via`.
