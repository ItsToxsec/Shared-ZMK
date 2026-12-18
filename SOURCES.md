# Source provenance

Primary OLED receiver: [jfedor2/hid-remapper release r2026-11-26](https://github.com/jfedor2/hid-remapper/releases/tag/r2026-11-26), commit `ccc5e06ff14c9414b3eea2c32b799a0e25717dd3`; the local `receiver/oled` source and preparation script add a battery dashboard and change two pin assignments.

Optional receiver: [jfedor2/hid-remapper](https://github.com/jfedor2/hid-remapper), MIT license; Raytac port from [lh-128/hid-remapper PR #339](https://github.com/jfedor2/hid-remapper/pull/339), commit `2e5519ebecd68fb4a3a4556bc65ef701e843b68d`. The upstream sources (including their licenses) are checked out at build time, not reproduced here.

Keyboard configuration snapshots from your repositories:

- [Glove80](https://github.com/ItsToxsec/Glove80_zmk/tree/f67901a8577e6184a362f45e1653e156209a5213) (`main`); MoErgo firmware pinned at `ce69e85f585c724142aae37ddf8a7e019ff19e93`.
- [Urchin](https://github.com/ItsToxsec/urchin-zmk/tree/72c7c55f554b9743e0037452f01df72b65b48fd2) (`main`).
- [Ferris Sweep](https://github.com/ItsToxsec/FSweep-zmk/tree/924f7ada335488f87479e3dd51b3b4e27667b4a0) (`main`).
- [Skeletyl](https://github.com/ItsToxsec/Skeletyl_zmk/tree/726195331988006dc960976218133a8a6c86ca28) (`Miryoku`, complete split).

Original wiring and keymaps are preserved. Build manifests and matrices are pinned or adjusted for standalone BLE central/peripheral operation. Skeletyl enables pointing to support its existing keymap. Skeletyl corrects the invalid `LBR` keycode to `LBRC`, renames the `ALT` layer macro to avoid collision with the modifier, explicitly uses `LALT` for its thumb Alt keys, and builds its existing Studio binding. The Glove80 and Ferris Sweep keymaps match their current source branches exactly. Urchin was refreshed to the source branch listed above, including its number/symbol-layer right thumb Shift binding. Skeletyl matches its source with the compile corrections noted above. Central builds enable split battery reporting and the Glove80 name is made explicit.

The Skeletyl Studio key positions follow the flat 3x5+3 layout geometry in [QMK's Skeletyl metadata](https://github.com/qmk/qmk_firmware/blob/master/keyboards/bastardkb/skeletyl/info.json). Only UI positions are taken from the geometry; the original ZMK scan GPIOs and matrix map are unchanged.
