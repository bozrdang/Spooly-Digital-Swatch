# Fixed-page menus — 0.24.1-ha.18

Application firmware for the existing Waveshare ESP32-S3-Touch-LCD-7 (800 × 480).

- Display, Home Assistant/Spooly, MQTT, device/security, update and system settings are divided into two fixed pages. Previous/Next and a page count are in the footer. Pending edits survive page changes; use the existing save action to apply them.
- Printer selection (five printers per page), Wi-Fi networks (five per page), time zones (six per page) and alerts (four per page) no longer require scrolling. The existing spool and storage pickers already use pages.
- Page navigation is instant in layout terms: no scrolling or slide animation, and only visible list rows are constructed. It does still require rendering the new page, and network operations still take their usual time.
- Text fields open a separate editor with a full keyboard and Done/Cancel actions.
- AMS dashboard layout, quarter-height color swatches, Spooly data and assignments, HA discovery/backlight and update screen remain in place.

## Install
Upload the separately compiled application .bin through the current panel's local /update page. Existing settings should be preserved. Do not install this build on a 1024 × 600 model.

## Validation
PlatformIO successfully built waveshare-s3-lcd7; esptool validates the application image. Native LVGL tests at 800 × 480 exercise the real menu, Wi-Fi, timezone, printer and alert view code with mock hardware/services. They verify visible row bounds, fixed page controls, disabled boundaries, retained inputs, keyboard save/cancel, later-page selections and alert page clamping. They do not measure real panel performance or exercise the actual touch controller, Wi-Fi, or Spooly server. Physical hardware testing remains outstanding.
