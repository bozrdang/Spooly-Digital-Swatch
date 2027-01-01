## Alert acknowledgment and priority slot borders

- Open Alerts from the red header banner and tap **Acknowledge** next to an incident. The normal header returns when all critical alerts have been acknowledged.
- Acknowledged alerts remain listed. The affected slot retains its red border until the underlying alert clears; red overrides orange printing borders, while the printing badge stays visible.
- Repeat snapshots preserve acknowledgment for the same incident. New or changed incidents reappear. Switching printers or rebooting resets panel-local acknowledgments. No printer or Spooly state is changed.
- Firmware update notifications remain independent.

**Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600) only.** Native regression tests and the 7B firmware build passed; physical display testing of this version is pending. Use the application image for existing panels (or the built-in update menu), and the factory image at offset 0x0 for a new board. See [installation instructions](https://github.com/bozrdang/Spooly-Digital-Swatch/blob/main/INSTALLATION.md).
