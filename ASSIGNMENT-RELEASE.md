# Waveshare Spooly Direct v0.24.1-ha.10

This release builds on ha.9's adaptive smoked-glass dashboard and native verified HTTPS transport.

## What's new

- On a 1–9 slot Spooly Direct dashboard, tapping a slot opens the assignment picker instead of the old AMS detail page. HA mode and larger legacy grouped layouts retain their previous navigation.
- The picker displays active (non-archived) Spooly inventory, color, spool number, name, material, manufacturer, location (where provided), and remaining weight. Search supports multiple words and spool numbers. Previous/Next browse five entries at a time.
- Tap a spool, review the printer and slot, and confirm. Unassign requires confirmation too, and does not delete the spool. Changes affect Spooly's inventory, not physical printer settings.
- The request uses the actual opaque Spooly slot ID, not the visible H3C number. Fresh slot verification rejects stale and ambiguous targets and spools assigned to another slot; unassign that other slot first. If Spooly reports a different color, explicit second confirmation is required. Other conflicts are reported without overriding them. Network writes are not automatically retried.
- After any write attempt, the existing network worker triggers a dashboard refresh. If the result is uncertain, return to AMS View and verify before another write.
- All network work continues on the existing worker. Inventory retrieval is paginated and bounded to available memory and 5,000 spools.
- Waveshare-specific RGB scanout recovery: schedule a DMA re-sync on VSYNC after large redraws and at most every 500ms while the display loop is running. This addresses the cyclic horizontal shift observed on physical panels when PSRAM/DMA bandwidth is contested. The existing 14 MHz timing, single PSRAM framebuffer and backlight settings are preserved. Bounce buffers remain disabled.

## Installation and setup

1. Upload the **application** firmware binary using the panel web portal's local firmware update function. Do not erase flash or upload as a factory image. The same partition layout and stored settings are retained.
2. In Spooly, enable Slot Autopilot. Create or select an Other API key with **May also change** enabled. Keep the key private; the existing read-only key still works for monitoring only.
3. In the panel's Data settings, keep Spooly Direct active, enter the write-enabled key and save. No Home Assistant, MQTT, Bambuddy or printer LAN-only mode is necessary.
4. Tap a slot, confirm that the correct printer/slot appears, and choose a spool that is physically loaded. Test on an idle printer first.

## Verification and limits

- Native host LVGL test renders the picker/confirmation screens and checks search, pagination, current spool, explicit confirmation, mismatch handling, unassign cancellation, and navigation. API responses are simulated.
- Native C++ tests verify H3C 1–9 adaptive geometry and canonicalized labels with opaque slot ID and raw slot name preserved. Preflight tests check stale and ambiguous identity, duplicate assignment and invalid path IDs.
- Build target: waveshare-s3-lcd7. No account secrets are bundled. Live writes and real LCD timing have not been tested on the user's panel; confirm behavior with a real idle printer.
- If the LCD still wraps, capture the device's screenshot.png during the fault and compare it with a photo of the physical glass. A normal screenshot with a shifted LCD confirms a scanout problem; a shifted screenshot would indicate a framebuffer/rendering problem.

## References

https://spooly.eu/en/docs/api/slots
https://spooly.eu/en/docs/api/spools
https://spooly.eu/en/docs/errors
https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/lcd/rgb_lcd.html
