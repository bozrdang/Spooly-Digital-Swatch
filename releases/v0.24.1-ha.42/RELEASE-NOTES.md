## Waveshare 7B — optional printer model fallbacks

Spooly may return no printer model even when a printer has been named. In the panel's local web console, open **Status → Printer model fallbacks** and save a model (e.g. H3C, H2D or P2S) beside each printer. Leave it blank and save to clear. The setting is local to this panel, persists in NVS, follows the full Spooly printer ID even if renamed, and applies to the regular and critical-alert headers, printer selection and new assignment screens. A real model supplied by Spooly takes precedence. No printer or inventory operation is performed and no reboot is needed after saving a model.

**Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600) only.** Existing installations: use the update notification or Firmware Update menu (ha.39+) or upload the application image through the web console. New stock 7B panels: use the factory image at USB offset 0x0. Do not cross-flash the 800 × 480 model.

[Installation instructions](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/INSTALLATION.md) · [Changelog](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/CHANGELOG.md)

Native model persistence, mapper, header and paged-menu tests and the 7B build passed. Physical panel verification is pending.
