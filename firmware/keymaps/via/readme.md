# Takt11800 for VIA

Use the VIA firmware with the [VIA v3 keyboard definition](takt11800.json).
The Vial build is separate.

## Flash the keyboard

Back up any remaps first. Hold **Esc** while plugging in the keyboard to
enter STM32 DFU. This resets saved settings. Release Esc and flash
`vuckale_takt11800_firmware_via.bin` with QMK Toolbox or run the following command
from the QMK root.

```sh
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D vuckale_takt11800_firmware_via.bin
```

## Load the keyboard definition

1. Open [VIA](https://usevia.app/) in Chrome or Edge.
2. In **Settings**, enable **Show Design tab**.
3. In **Design**, leave **Use V2 definitions** off and load
   `keyboards/vuckale/takt11800/firmware/keymaps/via/takt11800.json`.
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

- **Pointer speed** multiplies cursor travel on both axes in half steps,
  from 1 (0.5×) to 15 (7.5×). The default is 14 (7×). Fractions of a pixel
  carry over to the next movement, so slow rolls stay smooth. Pointer speed
  does not affect scrolling. It sets the speed of fast rolls. Slow rolls move
  at as little as 3/8 of it, so the cursor moves in smaller steps.
  Each movement is spread over a few milliseconds so the cursor glides instead
  of jumping. To tune either, set `TAKT_ACCEL_BASE` (7 turns acceleration off)
  or `TAKT_SMOOTH_DIVISOR` (1 turns spreading off) in `config.h`; see
  `takt_trackball.h`.
- **Horizontal scroll speed** and **Vertical scroll speed** range from 1
  (slowest) to 20 (fastest). Both default to 3.
- **Reverse left/right scrolling** and **Reverse up/down scrolling** swap
  the directions independently. Both switches start off.
- **Restore trackball defaults** sets pointer speed to 14 (7×) and both
  scroll speeds to 3. It turns off both direction switches and restores the button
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

Firmware that stored pointer speed as a whole multiple (1× to 10×) keeps it
after the update: 1×–7× become 2–14, and 8×–10× become the new maximum, 7.5×.

## Rebuild

From the root of this QMK checkout, run
`qmk compile -kb vuckale/takt11800/firmware -km via`.

## Trackball diagnostics

The VIA keymap has an optional diagnostic build that prints what the trackball
reports. Use it after swapping the trackball or changing its wiring, or if the
pointer hitches.

```sh
qmk compile -kb vuckale/takt11800/firmware -km via -e TRACKBALL_DIAG=yes
```

Flash it, open `qmk console` or QMK Toolbox and roll the ball. Once a second,
while the ball moves, it prints a line like this:

```
tb res=4/mm scale=1:1 rate=100 | pkts=100 err=0 bad=0 ovf=0 moves=88 odd=76 max=7,4 sum=354,-166
```

| Field | Meaning |
|---|---|
| `res`, `scale`, `rate` | Resolution, scaling and sample rate the trackball says it uses |
| `pkts` | Complete packets per second |
| `err` | Packets dropped because a byte was missing or out of order. Each one loses movement and causes a small hitch. Should be 0. |
| `bad` | Bytes that failed the PS/2 parity or framing check. Should be 0. |
| `ovf` | Readings too large for the protocol. Should be 0. |
| `moves` | Packets with movement |
| `odd` | Moves with an odd value. 0 while rolling slowly means the trackball doubles its counts to fake a higher resolution. |
| `max`, `sum` | Largest and total movement on X and Y |

The trackball sends packets on its own, so `pkts` only counts while the ball
moves or a button changes. To read `res`, `scale` and `rate`, the first report
briefly pauses the trackball. Ignore any `err` or `bad` in that first line.

The console also shows the startup log (`T3` lines) every two seconds. Flash the
normal build when you're done.
