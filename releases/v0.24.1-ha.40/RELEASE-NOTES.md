## Optional NFC spool assignment

**Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600) only.** NFC is disabled by default; the firmware works without a reader.

- Optional Elechouse PN532 V3 in HSU (UART) mode, using the 7B UART2 header. **Do not connect to I²C:** the PN532 address conflicts with the display-control expander.
- Enable **Menu → Device → page 3 → Enable NFC scanning**. Tap a printer slot, choose **Scan NFC**, hold a linked tag near the reader, and confirm the matching spool. Manual **Browse spools** remains available.
- The lookup uses the NFC UID already linked to Spooly by the scale, without loading the complete inventory. Only a uniquely matched active spool can be selected. Assignment needs the existing write-enabled Spooly key and Slot Autopilot; it always requires confirmation.
- See the [installation and wiring guide](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/INSTALLATION.md#optional-nfc-reader) before connecting the reader. No tag writing, spool creation, or background scanning.

Install using the update notification or **Menu → Firmware Update** on ha.39+. For manual updates use the application image, not the factory image. Stock 7B panels use the factory image at offset 0x0. Do not cross-flash the original 800 × 480 model.

The 7B build, PN532 protocol, native assignment and paginated menu tests passed. The merged and application images were verified. Physical NFC reader, existing tags, live Spooly lookup and actual assignments still need testing on hardware.
