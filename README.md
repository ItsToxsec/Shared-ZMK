# Shared ZMK keyboards — Raytac universal receiver

One USB receiver for **Glove80, Urchin, Ferris Sweep and Skeletyl**. It uses Bluetooth LE HID-over-GATT (HOGP) as a host, then presents standard USB HID reports to your computer. The receiver is not a ZMK split central. Each keyboard's own central still processes its keymap and talks to its other half.

## Status

Experimental first implementation. The receiver is based on the MIT-licensed [HID Remapper](https://github.com/jfedor2/hid-remapper) and the unmerged [Raytac board port, PR #339](https://github.com/jfedor2/hid-remapper/pull/339) by lh-128, pinned to commit `2e5519ebecd68fb4a3a4556bc65ef701e843b68d`. That port has been tested by its author with two BLE mice, not these four ZMK keyboards. Compilation and physical behavior of this combined project must be verified before relying on it.

The pinned bridge has eight simultaneous BLE connections and 32 stored bonds configured; no reflashing between keyboards is required. It forwards input from all currently connected keyboards. It does **not** implement exclusive selection on the Raytac button. Switch by using an alternate Bluetooth profile or turning off the keyboard you're not using; you can leave multiple paired/connected if desired. There is no need to move the receiver when changing keyboards. USB HID output does not require PC Bluetooth; older BIOS support and all consumer/mouse usages are not guaranteed. This architecture does not provide the original split-dongle battery savings (each keyboard keeps its own central).

## Architecture comparison

[jbkeg/zmk-config](https://github.com/jbkeg/zmk-config/blob/main/docs/dongle.md) is a useful example of a multi-keyboard workspace and CI organization. Its keyboard-specific dongle firmware requires reflashing to switch configurations; the shared scanner only observes status. Shared-ZMK instead uses a generic BLE HID-to-USB receiver, because all four keyboards must work with one image and no dongle reflashing.

## Build

Open [Actions](https://github.com/ItsToxsec/Shared-ZMK/actions), then **Build shared receiver and keyboards**. Use Run workflow if needed. The jobs independently produce:

| Artifact | Use |
| --- | --- |
| `raytac-receiver` | `shared_raytac_dongle.zip` (Nordic DFU package), application HEX for debugging/recovery, checksum |
| `glove80-firmware` | `glove80.uf2` (MoErgo combined image) |
| `urchin-firmware` | left central and right peripheral UF2, settings reset |
| `ferris-sweep-firmware` | left central and right peripheral UF2, settings reset |
| `skeletyl-firmware` | left central and right peripheral UF2, settings reset |

Keyboard configurations live under `keyboards/<keyboard>/config`. These are snapshots of your existing ordinary (non-dongle) ZMK branches; editing them now in this repository changes the next build. The workflows don't modify the original repositories. This keeps the Glove80 MoErgo toolchain, the Urchin ZMK v0.3.0 toolchain, and the Ferris Sweep Sky-bro fork separate. Skeletyl uses your complete Miryoku branch (ZMK v0.3.0) rather than the incomplete master branch.

## Flashing the Raytac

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
2. Briefly press the Raytac user button or select **Pair new device** in the HID Remapper configuration UI. The status LED indicates pairing mode.
3. Type a few keys and confirm input in a text editor. Exit pairing mode after the device is bonded if needed.
4. Repeat for all four keyboards. The receiver stores bonds; use the same BLE profile from each keyboard in the future. The profile number is local to that keyboard, so all four may use profile 3.
5. Verify all four reconnect after unplugging/replugging the receiver. Turn off or switch profiles on keyboards you don't want to use. All connected keyboards can send input.

| Keyboard | Normal BLE central | Pairing controls |
| --- | --- | --- |
| Glove80 | Left (MoErgo default) | Existing BLE profile macros and BT clear in your keymap |
| Urchin | Left | Existing media/setup layer: BLE profile macros, BT clear |
| Ferris Sweep | Left | Existing media/setup layer: BLE profile macros, BT clear |
| Skeletyl | Left | Existing media layer: BLE profile selection, BLE/USB output and BT clear |

Skeletyl uses the pin mapping and existing Bluetooth controls from your Miryoku branch, which defines both halves. No new pin mapping assumptions were needed.

## Testing and troubleshooting

- Verify CI finishes for the receiver and every keyboard before flashing its image.
- Verify both halves of each keyboard work independently as a normal BLE keyboard with a computer before pairing to the Raytac.
- Test every key, held modifiers, key release, media keys, mouse behavior (if used), sleep/wake and reconnection.
- Test hot switches between all four without reflashing and all four simultaneously. Keep a wired keyboard available for recovery. If a report is stuck or a key is missing, disconnect the receiver and use the normal keyboard BLE connection while debugging.
- Keep `unmapped inputs passthrough` enabled in HID Remapper; this passes keyboard HID usages without remapping.
- The long-press/Forget all devices action erases the receiver's bonds; it is not a keyboard switch. The web UI firmware-upgrade action is not supported by this stock Raytac DFU port.
- [HID Remapper BLE docs](https://github.com/jfedor2/hid-remapper/blob/master/BLUETOOTH.md) and [ZMK split roles](https://zmk.dev/docs/features/split-keyboards).

Receiver source and board support remain upstream and are checked out at a fixed commit during CI. See [SOURCES.md](SOURCES.md) for provenance. This project does not contain or distribute the Nordic SDK or bootloader.
