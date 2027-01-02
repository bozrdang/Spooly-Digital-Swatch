# Spooly Digital Swatch

An independent, Spooly-connected fork of [Filaman Digital Swatches](https://github.com/wolfrage76/Filaman-Digital-Swatches) for the **Waveshare ESP32-S3-Touch-LCD-7B** (1024 × 600, 16 MB flash, 8 MB PSRAM).

**Current firmware: v0.24.1-ha.47** · [Firmware releases](https://github.com/bozrdang/Spooly-Digital-Swatch/releases) · [Repository downloads](releases/v0.24.1-ha.47/) · [Installation instructions](INSTALLATION.md)

## Interface preview

Screenshots rendered from the Waveshare 7B firmware (1024 × 600) using sample data.

**Nine-slot H3C layout** — active printing, filament colors, brand logos, empty slots, and yellow-highlighted loaded slots awaiting assignment.

![Nine-slot H3C AMS View with active printing and unassigned slots](docs/images/spooly-7b-ams-9-slots.png)

| Four-slot AMS layout | NFC spool assignment |
| :---: | :---: |
| [![Four-slot AMS View with a low-filament warning](docs/images/spooly-7b-ams-4-slots.png)](docs/images/spooly-7b-ams-4-slots.png) | [![NFC spool assignment confirmation with a two-color swatch](docs/images/spooly-7b-nfc-confirm.png)](docs/images/spooly-7b-nfc-confirm.png) |

## Features

- Direct [Spooly.eu](https://spooly.eu) integration; no Home Assistant, MQTT broker, Bambuddy, Spoolman or printer LAN-only mode required.
- Adaptive 1–9 slot displays, with the H3C's four centered even-numbered slots behind the five odd-numbered slots.
- Filament color swatches, bold material names, italic color names, 32 monochrome manufacturer logos, remaining weight and percentage, and active printing indicators.
- Printer-reported material and color swatches on loaded but unassigned slots when provided by the enhanced Spooly `/slots` API, with a golden-yellow outline, tinted glass, muted filament heading, and **Spooly is asking**. Inventory quantities are shown only for assigned spools.
- Spool assignment, unassignment and storage-location selection with suitable Spooly API permissions.
- Optional PN532 NFC reader on the 7B UART2 connector: scan an already-linked Spooly tag to find and confirm a spool assignment. Disabled by default. See [wiring and setup](INSTALLATION.md#optional-nfc-reader).
- Color previews in assignment confirmations, side-by-side comparisons for reported color mismatches, and compact paged settings.
- Printer names include the model when available, with optional per-printer model fallbacks in the local web console when Spooly returns no model; critical alerts replace the AMS View status header and open the Alerts page when tapped. H3C alert slot labels match the card numbering. Acknowledge alerts individually to hide their banners. Slot borders highlight printing (orange) or a pending spool assignment (yellow), not alerts; critical remaining grams and percentage use the original salmon warning color.
- A demonstration mode, adjustable white balance and independent display sleep timers.
- On-screen firmware update notification and confirmed installation from this repository's official 7B releases.
- Optional Home Assistant discovery and display-only control.

## Get started

| File | Use |
| --- | --- |
| [Factory firmware](https://github.com/bozrdang/Spooly-Digital-Swatch/releases/download/v0.24.1-ha.47/factory-waveshare-7b-spooly-ha.47.bin) | First installation on a stock 7B over USB at offset `0x0` |
| [Application firmware](https://github.com/bozrdang/Spooly-Digital-Swatch/releases/download/v0.24.1-ha.47/firmware-waveshare-7b-spooly-ha.47.bin) | Update an already running 7B via its local web console |
| [SHA-256 checksums](https://github.com/bozrdang/Spooly-Digital-Swatch/releases/download/v0.24.1-ha.47/SHA256SUMS) | Verify the downloaded images |

**Do not cross-flash** the 800 × 480 Waveshare 7 and the 1024 × 600 Waveshare 7B. Current releases target the 7B only.

1. Follow [INSTALLATION.md](INSTALLATION.md) to flash or update your panel.
2. Join Wi-Fi and select Spooly Direct as the data source.
3. Enter your own Spooly API key on the panel; never commit credentials.

## Documentation

- [INSTALLATION.md](INSTALLATION.md) — first flash, configuration, assignment, troubleshooting, and compiling from source.
- [CHANGELOG.md](CHANGELOG.md) — changes by version and validation history.
- [HOME_ASSISTANT.md](HOME_ASSISTANT.md) — optional discovery, display automations, and HA data-source setup.
- [UPSTREAM_README.md](UPSTREAM_README.md) — original Filaman project documentation for reference, not installation instructions for this fork.

From ha.39 onward, the panel checks this repository for newer compatible releases automatically. An orange **Update available** indicator appears in AMS View; tap it to review and confirm installation. Updates never install automatically. Install ha.39 manually once if upgrading from an earlier version.

## Contributors

- **[bozrdang](https://github.com/bozrdang)** — project maintainer, feature direction, and device testing.
- **[ChatGPT (OpenAI)](https://chatgpt.com/)** ([Codex on GitHub](https://github.com/codex)) — AI-assisted firmware development, interface design, debugging, build verification, documentation, and release preparation.
- **[wolfrage76 and Filaman Digital Swatches contributors](https://github.com/wolfrage76/Filaman-Digital-Swatches/graphs/contributors)** — original upstream project.

## License and attribution

Based on Filaman Digital Swatches commit `9fea7b059efae7ba3ff97bb8226e001d35fd4cd2`. The original [LICENSE](LICENSE), upstream documentation and attribution are retained. Font licenses and [manufacturer logo sources](assets/manufacturer-logos/SOURCES.md) are kept alongside their assets. Manufacturer marks belong to their respective owners. This is an independent community project, not an official Spooly or Waveshare product.
