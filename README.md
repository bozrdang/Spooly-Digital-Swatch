# Spooly Digital Swatch

An independent, Spooly-connected fork of [Filaman Digital Swatches](https://github.com/wolfrage76/Filaman-Digital-Swatches), designed for the Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600).

**Current release: v0.24.1-ha.38.** The factory flash image and application-only update are in [firmware downloads](releases/v0.24.1-ha.38/). Choose the image for the 7B only.

## Features

- Direct Spooly.eu integration — no MQTT broker, Bambuddy, Home Assistant, or printer LAN-only mode required.
- Adaptive 1–9 slot displays, including the H3C staggered 9-slot layout.
- Filament colors, material types, manufacturer logos, remaining amounts, and active printing indicators.
- Spool assignment and storage locations (requires suitable Spooly API permissions).
- Paged menus, demo mode, display sleep and white-balance settings.
- Optional Home Assistant integration and display-only control.

## Installation

- **New 7B:** flash the factory image at address `0x0` over USB. Do not use it for a web firmware update.
- **Existing 7B:** use the application-only image in the panel's web configuration Firmware tab. Do not erase flash or select a factory image for this update.
- Configure Wi-Fi and choose Spooly Direct in the data-source settings. Enter your own API key in the panel, never in this repository.
- See [setup](SETUP.md), [Spooly Direct](SPOOLY-DIRECT.md), [release notes](WAVESHARE-7B-RELEASE.md), and [display control](DISPLAY-CONTROL.md) for details.

## Building

Install Python and PlatformIO, then from the repository root run:

```sh
pio run -d firmware -e waveshare-s3-lcd7b
```

The application image is written to `firmware/.pio/build/waveshare-s3-lcd7b/firmware.bin`. The original 800×480 board source is retained for reference, but current releases target the 7B only.

The upstream automatic updater remains disabled in this fork to avoid accidentally installing incompatible upstream images. Use the verified application binaries from this repository for manual firmware updates.

## License and attribution

Based on Filaman Digital Swatches commit `9fea7b059efae7ba3ff97bb8226e001d35fd4cd2`. Original upstream license, attribution and documentation are preserved in [LICENSE](LICENSE) and [UPSTREAM_README.md](UPSTREAM_README.md). Manufacturer marks remain the property of their respective owners. This is an independent community project, not an official Spooly or Waveshare product.
