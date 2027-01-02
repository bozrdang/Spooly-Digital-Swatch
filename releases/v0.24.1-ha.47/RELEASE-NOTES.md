# Spooly Digital Swatch v0.24.1-ha.47 — Waveshare 7B

## What's new

- Loaded but unassigned Spooly slots now have a golden-yellow outline and tinted glass surface, with a very light tint on their reported color swatches.
- Muted material text matches the Empty label; **Spooly is asking** appears in yellow below **Unassigned**.
- Empty or unreported slots do not acquire the yellow treatment. Assigned cards return to the normal outline or orange printing border. Red remains reserved for the critical alert header.
- Existing Spooly Direct, NFC/manual assignment, alert acknowledgment, and live inventory behavior are unchanged.

See the [README preview](https://github.com/bozrdang/Spooly-Digital-Swatch#interface-preview).

## Firmware files

- `firmware-waveshare-7b-spooly-ha.47.bin`: application OTA update, preserves settings.
- `factory-waveshare-7b-spooly-ha.47.bin`: first USB installation at offset 0x0; may replace settings.
- `SHA256SUMS`: SHA-256 checksums.

For Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600) only. On ha.39 or newer, check **Menu → Firmware Update** or tap the update notice; manual web updates remain supported.

Native LVGL layout, state transition, API mapper, alert acknowledgment and menu tests passed. Compiled and checked for the 7B; physical panel and live API verification pending.
