# Takt11800 Vial firmware

## Flash and connect

1. Back up any existing remaps. Holding **Esc** while plugging in the keyboard
   enters STM32 DFU through Bootmagic and resets saved settings. Release Esc
   once the bootloader appears.
2. Flash `vuckale_takt11800_firmware_vial.bin` with QMK Toolbox or run this command
   from the directory containing the binary.

   ```sh
   dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D vuckale_takt11800_firmware_vial.bin
   ```

3. Open [Vial](https://vial.rocks/) and connect to **Takt11800**. The layout
   is embedded in the firmware. When Vial requests an unlock, hold **Esc**
   and **Right Arrow** together until the prompt closes.

## Layout

The default is ANSI with bottom row A (7u spacebar). In the **Layout** tab,
choose the [bottom row marked A–E on the PCB](https://github.com/vuckale/takt11800#extended-layout)
and enable any installed split keys or ISO Enter. These options change which
switches Vial shows. You can remap each visible switch in **Keymap**.

The isolated key to the right of the navigation cluster toggles layer 1.
This layer starts transparent, so keys keep their layer 0 actions until
remapped. The right half of a split right Shift activates layer 1 while held.

## Rebuild

Use [Vial-QMK](https://github.com/vial-kb/vial-qmk) with the QMK CLI and
ARM toolchain installed. The upstream QMK tree lacks the Vial protocol.
Run these commands from the root of this QMK checkout to build in a separate
directory at the tested Vial-QMK revision.

```sh
vial_dir=$(mktemp -d)
git clone https://github.com/vial-kb/vial-qmk.git "$vial_dir"
git -C "$vial_dir" checkout dd43959ae5c08d8a28d38a1acf7b04e86b14a344
git -C "$vial_dir" submodule update --init lib/chibios lib/chibios-contrib lib/lufa lib/printf
mkdir -p "$vial_dir/keyboards/vuckale"
cp -R keyboards/vuckale/takt11800 "$vial_dir/keyboards/vuckale/"
QMK_HOME="$vial_dir" make -C "$vial_dir" SKIP_GIT=yes vuckale/takt11800/firmware:vial
cp "$vial_dir/vuckale_takt11800_firmware_vial.bin" .
```
