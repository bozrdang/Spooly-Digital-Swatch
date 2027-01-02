# Spooly Digital Swatch v0.24.1-ha.46 — Waveshare 7B

## What's new

- Spooly Direct uses the enhanced `/slots` API to show the reported material and color swatch even before a physically loaded spool is assigned to Spooly inventory.
- Loaded but unassigned slots retain a muted **Unassigned** label; explicitly unloaded slots show **Empty**. Missing report data falls back to the older Unassigned behavior.
- No guessed brand, filament color name or inventory quantity; assigned spools retain their normal inventory information. NFC and manual assignment continue to use the existing confirmation flow.
- Preserves ha.45 alert styling: standard/printing-only borders, salmon critical weight text, and an acknowledgeable red header banner.

## Files

- `firmware-waveshare-7b-spooly-ha.46.bin`: application OTA update, preserves settings.
- `factory-waveshare-7b-spooly-ha.46.bin`: first USB flash at 0x0, may replace settings.
- `SHA256SUMS`: SHA-256 checksums.

For the 1024 × 600 Waveshare ESP32-S3-Touch-LCD-7B only. If running ha.39 or newer, use the on-screen update notification or Menu → Firmware Update; manual web updates remain available. See [installation instructions](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/INSTALLATION.md).

Validation: 7B build, factory image merge, enhanced API mapper and response-filter fixtures, alert acknowledgment, and native LVGL adaptive layout/menu tests passed. Live Spooly data and physical display verification still pending.
