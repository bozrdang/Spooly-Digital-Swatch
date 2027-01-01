## Waveshare 7B — NFC reliability and alert/interface refinements

- Retains the PN532 UART wake-sequence fix verified with the maintainer's Elechouse PN532 V3 reader. NFC remains optional and off by default.
- NFC and manual spool assignment confirmations now include color swatches; mismatch confirmations compare printer-reported color/material with the selected spool when the API supplies those details.
- Printer name/model labels, a tappable red critical-alert banner on AMS View, and H3C alert slot numbering consistent with the cards (1–9).
- Condensed Device, Firmware Update and System settings; NFC is now on Device page 2.
- Spool assignment still requires explicit confirmation and write-enabled API permissions. Unassigned cards still reflect inventory assignments, not necessarily physically empty trays.

**Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600) only.** Existing installations: use the update notification or Firmware Update menu (ha.39+) or upload the application image through the web console. New stock 7B panels: use the factory image at USB offset 0x0. Do not cross-flash the 800 × 480 model.

[Installation and NFC wiring](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/INSTALLATION.md) · [Changelog](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/CHANGELOG.md)

Native mapping, PN532 protocol, assignment and paged-menu tests and the final 7B build passed. Working NFC scan and assignment were confirmed on the maintainer's diagnostic firmware; the final release has not undergone full physical-panel regression testing.
