## Firmware update notifications and verified upgrades

**Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600) only.**

- New orange **Update available** button in the AMS View header. Tap to review the installed and available firmware versions, then confirm installation.
- Checks this repository automatically once Wi-Fi and time are ready, then approximately hourly. Automatic checks are on by default and can be disabled in the Firmware Update menu; installation is never automatic.
- HTTPS certificate and hostname verification, exact 7B application asset, image size, SHA-256 digest and board marker checks before activation.
- Retains the themed update progress screen, Spooly integration and saved settings. The manual local web uploader remains available.

**Already installed:** upgrade to this release manually once using the application image in the Firmware tab. Later releases can be installed directly from the touchscreen. New stock 7B boards use the factory image at offset 0x0 over USB. Do not cross-flash with the original 800 × 480 Waveshare model.

The 7B build and native release metadata/notification/menu tests passed. The merged factory image and application image were verified. Actual on-device GitHub download, display, and OTA installation still need hardware testing.
