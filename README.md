# Shared ZMK keyboards — nRF52840 OLED universal receiver

All four profiles and their receiver builds passed the testing-branch compile check before being merged into main. Physical hardware testing is still required.

One USB receiver for **Glove80, Urchin, Ferris Sweep and Skeletyl**. It uses Bluetooth LE HID-over-GATT (HOGP) as a host, then presents standard USB HID reports to your computer. The receiver is not a ZMK split central. Each keyboard's own central still processes its keymap and talks to its other half.

## Status

The primary receiver targets a **nice!nano v2-compatible nRF52840 Pro Micro / SuperMini with the Adafruit-compatible UF2 bootloader**. It uses [HID Remapper](https://github.com/jfedor2/hid-remapper) release `r2026-11-26` (commit `ccc5e06ff14c9414b3eea2c32b799a0e25717dd3`) with a Shared-ZMK SSD1306 battery dashboard. The existing Raytac receiver remains an optional fallback without an OLED. Hardware validation of the four keyboards and the new receiver is still required.

The pinned bridge has eight simultaneous BLE connections and 32 stored bonds configured; no reflashing between keyboards is required. It forwards input from all currently connected keyboards. It does **not** implement exclusive selection on the receiver button. Switch by using an alternate Bluetooth profile or turning off the keyboard you're not using; you can leave multiple paired/connected if desired. There is no need to move the receiver when changing keyboards. USB HID output does not require PC Bluetooth; older BIOS support and all consumer/mouse usages are not guaranteed. This architecture does not provide the original split-dongle battery savings (each keyboard keeps its own central).

## Architecture comparison

[jbkeg/zmk-config](https://github.com/jbkeg/zmk-config/blob/main/docs/dongle.md) is a useful example of a multi-keyboard workspace and CI organization. Its keyboard-specific dongle firmware requires reflashing to switch configurations; the shared scanner only observes status. Shared-ZMK instead uses a generic BLE HID-to-USB receiver, because all four keyboards must work with one image and no dongle reflashing.

## Build

Open [Actions](https://github.com/ItsToxsec/Shared-ZMK/actions), then **Build shared receiver and keyboards**. Use Run workflow if needed. After all six firmware build jobs succeed, the **Package all firmware (shared.zip)** job automatically publishes a single artifact named `shared`. Download it to obtain `shared.zip`, containing the receiver and keyboard outputs in separate folders, plus this documentation and a global SHA-256 checksum manifest. The individual job artifacts also remain available. The combined artifact is not published if any required build fails.

Individual outputs:

| Artifact | Use |
| --- | --- |
| `pro-micro-oled-receiver` | `shared_pro_micro_oled.uf2` — primary universal receiver with OLED |
| `raytac-receiver` (optional) | `shared_raytac_dongle.zip` (Nordic DFU package), application HEX for debugging/recovery, checksum |
| `glove80-firmware` | `glove80.uf2` (MoErgo combined image) |
| `urchin-firmware` | left central and right peripheral UF2, settings reset |
| `ferris-sweep-firmware` | left central and right peripheral UF2, settings reset |
| `skeletyl-firmware` | left central and right peripheral UF2, settings reset |

Keyboard configurations live under `keyboards/<keyboard>/config`. These are snapshots of your existing ordinary (non-dongle) ZMK branches; editing them now in this repository changes the next build. The workflows don't modify the original repositories. This keeps the Glove80 MoErgo toolchain, the Urchin ZMK v0.3.0 toolchain, and the Ferris Sweep Sky-bro fork separate. Skeletyl uses your complete Miryoku branch (ZMK v0.3.0) rather than the incomplete master branch.

## Wiring the OLED receiver

Use the **128×64 SSD1306 I²C display at address 0x3C**, like the Ferris Sweep OLED. Disconnect USB power before wiring. Use 3.3 V, not RAW/VBUS/5 V. Pin labels refer to the Pro Micro numbering; compare with the pinout of your specific clone.

| Device | Controller pin | nRF52840 pin |
| --- | --- | --- |
| OLED VCC | VCC (3.3 V) | — |
| OLED GND | GND | — |
| OLED SDA | D2 | P0.17 |
| OLED SCL | D3 | P0.20 |
| Optional pairing button | D4 to GND | P0.22 |
| Optional external activity LED | D5 via resistor to GND | P0.24 |

The original HID Remapper button/LED GPIO assignments were moved to D4 and D5 because D2/D3 are reserved for I²C. The onboard Bluetooth status LED is unchanged. The optional button starts pairing on a short press; holding it for over 3 seconds clears receiver bonds. You can alternatively pair from the HID Remapper web configurator, without an external button.

The dashboard shows the four keyboard names, connection status (+ online, - offline), and up to two standard BLE Battery Level (0x2A19) values per device, refreshing approximately every 20 seconds. `B1` and `B2` are shown in GATT attribute order, not assumed to be left/right. An unavailable reading displays `--`, and offline keyboards display no stale readings. ZMK battery proxy behavior may report the peripheral's last cached value while its half is disconnected; these are the values reported by the keyboard, not separately measured by the receiver. If the keyboard currently exposes only one battery, only one percentage is shown. The four central builds enable the ZMK split battery level fetching/proxy options. The screen identifies your boards by their BLE GAP device names (Glove80, Urchin, Sweep, Skeletyl); use these names in the keyboard configuration. If the OLED is disconnected the HID bridge still runs.

## Flashing the Pro Micro receiver (recommended)

1. Download the `pro-micro-oled-receiver` artifact from a successful Actions run and extract `shared_pro_micro_oled.uf2`.
2. Connect only the intended nRF52840 Pro Micro receiver to USB. Double-tap RESET (or briefly short RST to GND twice) to enter its UF2 bootloader.
3. Confirm that a UF2 boot drive appears. Copy `shared_pro_micro_oled.uf2` onto it. Do not flash this image to a Raytac, non-nRF52840 Pro Micro, or board with an incompatible bootloader.
4. Open the [HID Remapper Config](https://www.remapper.org/config/) page in Chromium, connect to the receiver, and pair the first keyboard as described below. If the configuration page offers a firmware-compatible version, use it.
5. Repeat pairing for every keyboard. The receiver keeps all four bonds, with no reflashing required for keyboard changes.

## Flashing the Raytac (optional fallback)

Target: **Raytac MDBT50Q-CX-40 USB-C nRF52840 dongle with stock Nordic USB DFU bootloader**. This matches the stock-DFU partition layout in your Urchin Raytac branch. Do not flash this application to a different model or bootloader.

1. Download and extract the `raytac-receiver` Actions artifact. Keep the inner `shared_raytac_dongle.zip` intact.
2. Save the working original firmware/DFU package for recovery. Disconnect the dongle, hold its button, plug it in, then release the button when the DFU LED starts pulsing. Confirm it enumerates as Nordic DFU.
3. With [Nordic nRF Util](https://www.nordicsemi.com/Products/Development-tools/nRF-Util), install its device command if necessary:
   ```sh
   nrfutil install device
   nrfutil device list
   nrfutil device program --firmware shared_raytac_dongle.zip --traits nordicDfu
   ```
   Connect only the intended DFU device to avoid ambiguity. If the tool reports incompatible firmware, stop instead of erasing the chip. The HEX is for the app only; never do a full-chip erase or write a UF2 intended for a different bootloader.
4. Unplug/replug. Open [HID Remapper Config](https://www.remapper.org/config/) in a Chromium-based browser. If the interface detects an older firmware, follow the offered version-compatible configuration link.

## Pairing the four keyboards

The receiver accepts normal Bluetooth HID keyboards, not individual ZMK split peripherals. Flash both halves with the normal keyboard firmware from this project if currently configured as a split-dongle peripheral. Restore each keyboard's normal left/right bond using the vendor instructions; if the split can't pair, reset bonds on both halves before restoring their correct firmware. Don't reset a working keyboard unnecessarily.

Pair one complete keyboard at a time. Power off the other keyboards or put them on separate BLE profiles during enrollment.

1. On the keyboard, select an unused ZMK BLE profile (for example profile 3), then select BLE output. Clear just that profile if it was already paired to another host and you intend to replace that pairing.
2. Briefly press the receiver's pairing button (D4 for the OLED version, original button for Raytac) or select **Pair new device** in the HID Remapper configuration UI. The status LED indicates pairing mode.
3. Type a few keys and confirm input in a text editor. Exit pairing mode after the device is bonded if needed.
4. Repeat for all four keyboards. The receiver stores bonds; use the same BLE profile from each keyboard in the future. The profile number is local to that keyboard, so all four may use profile 3.
5. Verify all four reconnect after unplugging/replugging the receiver. Turn off or switch profiles on keyboards you don't want to use. All connected keyboards can send input.

| Keyboard | Normal BLE central | Pairing controls |
| --- | --- | --- |
| Glove80 | Left (MoErgo default) | Existing BLE profile macros and BT clear in your keymap |
| Urchin | Left | Existing media/setup layer: BLE profile macros, BT clear |
| Ferris Sweep | Left | Existing media/setup layer: BLE profile macros, BT clear |
| Skeletyl | Left | Existing media layer: BLE profile selection, BLE/USB output and BT clear |

Skeletyl uses the pin mapping and existing Bluetooth controls from your Miryoku branch, which defines both halves. No new pin mapping assumptions were needed. Studio uses a 36-key flat layout with the existing matrix transform and right-half offset unchanged. This is a logical UI representation, not a model of the curved keywell.

## Testing and troubleshooting

- Verify CI finishes for the receiver and every keyboard before flashing its image.
- Verify both halves of each keyboard work independently as a normal BLE keyboard with a computer before pairing to the shared receiver.
- Test every key, held modifiers, key release, media keys, mouse behavior (if used), sleep/wake and reconnection.
- Test hot switches between all four without reflashing and all four simultaneously. Keep a wired keyboard available for recovery. If a report is stuck or a key is missing, disconnect the receiver and use the normal keyboard BLE connection while debugging.
- Keep `unmapped inputs passthrough` enabled in HID Remapper; this passes keyboard HID usages without remapping.
- The long-press/Forget all devices action erases the receiver's bonds; it is not a keyboard switch. The web UI firmware-upgrade action is not supported by the stock Raytac DFU port.
- [HID Remapper BLE docs](https://github.com/jfedor2/hid-remapper/blob/master/BLUETOOTH.md) and [ZMK split roles](https://zmk.dev/docs/features/split-keyboards).

Receiver source and board support are checked out at fixed commits during CI; the OLED additions and preparation script are tracked in this repository. See [SOURCES.md](SOURCES.md) for provenance. This project does not contain or distribute the Nordic SDK or bootloader.
