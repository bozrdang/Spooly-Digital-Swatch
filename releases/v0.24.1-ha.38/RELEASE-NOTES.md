# Spooly Digital Swatch v0.24.1-ha.38

For **Waveshare ESP32-S3-Touch-LCD-7B** (1024 × 600, ESP32-S3, 16 MB flash / 8 MB PSRAM). Do not use these images on the original 800 × 480 Waveshare 7.

## Downloads

- **factory-waveshare-7b-spooly-ha.38.bin** — first installation via USB at offset `0x0`. Use the correct board, and back up existing firmware/settings if needed.
- **firmware-waveshare-7b-spooly-ha.38.bin** — updates to an already running compatible 7B panel using its local web Firmware tab or `/update`. Normal application updates retain stored settings. Do not upload the factory image through the web update page.
- **SHA256SUMS** — checksums for both compiled images.
- The automatically attached source archives contain the source and documentation.

## Highlights

- Direct Spooly API integration; adaptive 1–9 slot layout including the H3C staggered rows.
- Quarter-height filament color swatches, bold materials, italic color names, and 32 manufacturer logos.
- Subdued unassigned cards and orange active printing indication.
- Spool assignment and storage-location picker with appropriate Spooly write permissions.
- Optional Home Assistant discovery and display control; paged menus and white balance.
- New in ha.38: a five-screen demo mode (off at boot), and corrected Never button order for both sleep timers.

See the [installation guide](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/INSTALLATION.md) and [changelog](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/CHANGELOG.md).

These are the previously compiled and verified images, not a fresh build. Native checks passed; physical testing of the latest changes is still pending. Automatic upstream firmware updates remain disabled. This is an independent project; it is not affiliated with Spooly or Waveshare.
